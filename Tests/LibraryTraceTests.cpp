// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "../App/LibraryTrace.hpp"
#include "../Tools/NativeTiming/Format.hpp"
#ifdef CYI_TEST_NATIVE
#include "../App/NativeTrace.hpp"
#include "../App/PagedTimingStore.hpp"
#endif
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <thread>
CYI_VALUE_DEFINE(UnsignedGauge, "Unsigned gauge", "bytes", UInt64);
CYI_COUNTER_DEFINE(Count, "Counter", "items");
CYI_TYPE_DEFINE(Details, "org.test.integration", 1, "application/json", "{\"type\":\"object\"}");
namespace {
unsigned checks = 0;
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        ++checks;                                                                                            \
        if (!(x))                                                                                            \
            throw std::runtime_error(std::string("Failed: ") + #x + " at line " + std::to_string(__LINE__)); \
    } while (false)
template <class T> T Get(std::ifstream &in) {
    T v{};
    if (!in.read(reinterpret_cast<char *>(&v), sizeof(v)))
        throw std::runtime_error("Truncated timing cache");
    return v;
}
std::string Text(std::ifstream &in) {
    auto n = Get<uint32_t>(in);
    std::string s(n, '\0');
    if (n && !in.read(&s[0], n))
        throw std::runtime_error("Truncated text");
    return s;
}
// Freeze the legacy wire subset independently of the current writer's minor version.
void Legacy10(const std::filesystem::path &source, const std::filesystem::path &target) {
    std::ifstream in(source, std::ios::binary);
    std::vector<char> bytes{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    CHECK(bytes.size() >= 32);
    bytes[10] = bytes[11] = 0;
    std::ofstream out(target, std::ios::binary);
    out.write(bytes.data(), 32);
    auto u32 = [&](size_t p) {
        uint32_t v = 0;
        for (unsigned i = 0; i < 4; ++i)
            v |= static_cast<uint32_t>(static_cast<unsigned char>(bytes.at(p + i))) << (8 * i);
        return v;
    };
    for (size_t p = 32; p < bytes.size();) {
        const auto size = u32(p);
        CHECK(size >= 4 && size <= bytes.size() - p - 8);
        const auto kind = static_cast<unsigned char>(bytes[p + 8]) |
                          (static_cast<unsigned char>(bytes[p + 9]) << 8);
        if (kind <= 5)
            out.write(bytes.data() + p, size + 8);
        p += size + 8;
    }
    CHECK(out.good());
}
void Cache(const std::filesystem::path &path, uint64_t scopes, uint64_t frame_count) {
    std::ifstream in(path, std::ios::binary);
    char magic[8];
    in.read(magic, 8);
    CHECK(!std::memcmp(magic, cynt::magic, 8));
    const auto timers = Get<uint32_t>(in);
    for (uint32_t i = 0; i < timers; ++i) {
        Get<uint64_t>(in);
        Text(in);
    }
    const auto tracks = Get<uint32_t>(in);
    uint64_t total = 0;
    for (uint32_t i = 0; i < tracks; ++i) {
        Get<uint64_t>(in);
        Text(in);
        auto count = Get<uint64_t>(in);
        total += count;
        double last = -1;
        unsigned previous_depth = 0;
        for (uint64_t j = 0; j < count; ++j) {
            auto e = Get<cynt::Event>(in);
            CHECK(e.start >= last);
            CHECK(e.end >= e.start);
            CHECK(e.timer < timers);
            if (j && e.start == last)
                CHECK(e.depth >= previous_depth);
            last = e.start;
            previous_depth = e.depth;
        }
    }
    CHECK(total == scopes);
    const auto frames = Get<uint64_t>(in);
    CHECK(frames == frame_count);
    for (uint64_t i = 0; i < frames; ++i) {
        auto f = Get<cynt::Frame>(in);
        CHECK(f.end >= f.start);
    }
    in.read(magic, 8);
    CHECK(!std::memcmp(magic, cynt::footer, 8));
    CHECK(Get<uint64_t>(in) == total + frames);
    CHECK(in.peek() == EOF);
}
} // namespace
int main(int argc, char **argv) {
    try {
        const int large_count = argc > 1 && std::string(argv[1]) == "--large-merge" ? 2200000 : 70000;
        namespace fs = std::filesystem;
        const fs::path directory = "library-import-test";
        fs::create_directories(directory);
        const auto trace = directory / "source.cytrace";
        cyi::Session session;
        cyi::Config config;
        config.file = trace.u8string();
        config.max_threads = 4;
        config.events_per_thread = 4096;
        config.background_thread = false;
        std::string error;
        CHECK(session.Start(config, error));
        CYI_THREAD_NAME("GameThread");
        const cyi::GpuQueue aligned{"Graphics", true, 0, cyi::NowNs()}, unaligned{"GPU domain"};
        for (uint64_t frame = 0; frame < 4; ++frame) {
            CYI_FRAME_BEGIN(frame);
            {
                CYI_SCOPE("parent");
                { CYI_SCOPE("child"); }
                CYI_COUNTER_ADD(Count, 2);
            }
            CYI_VALUE_SET(UnsignedGauge, UINT64_MAX - frame);
            CYI_EVENT("bookmark");
            const char detail[] = "{\"code\":7}";
            CYI_LOG_DATA(Warning, "App", "message", Details, cyi::Bytes{detail, sizeof(detail) - 1});
            const auto begin = cyi::NowNs() - aligned.cpu_origin_ns;
            CYI_GPU_ZONE("gpu", aligned, frame, begin, begin + 100);
            CYI_FRAME_END();
        }
        CYI_GPU_ZONE("relative", unaligned, 0, 100, 200);
        session.Stop();
        CHECK(session.Read().dropped == 0);
        std::shared_ptr<cyinsights::LibraryTraceData> data;
        cyinsights::CounterModel counters;
        CHECK(cyinsights::ExportLibraryTrace(trace, directory / "cache", data, counters, error));
        CHECK(data->summary.complete);
        CHECK(data->journal.size() == 9);
        CHECK(!data->warning.empty());
        CHECK(counters.series.size() == 2);
        bool exact = false, counted = false;
        for (size_t i = 0; i < counters.series.size(); ++i) {
            auto &series = counters.series[i];
            CHECK(series.samples.size() == 4);
            if (series.unsigned_values) {
                CHECK(series.Text(series.samples[0]) == "18446744073709551615");
                auto stats = counters.Stats(i, 0, 1000);
                CHECK(stats.minimum_sample == 3);
                CHECK(stats.maximum_sample == 0);
                CHECK(series.Value(series.samples[0]) > 0);
                auto bins = counters.Plot(i, 0, 1000, 1);
                CHECK(bins[0].minimum == 3);
                CHECK(bins[0].maximum == 0);
                exact = true;
            } else {
                CHECK(series.samples.back().integer == 8);
                counted = true;
            }
        }
        CHECK(exact && counted);
        Cache(directory / "cache" / "timing.cynt", 12, 4);
#ifdef CYI_TEST_NATIVE
        {
            cyinsights::NativeTrace native;
            CHECK(native.Start({}, trace, directory / "native", error, true));
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
            while (native.Busy() && std::chrono::steady_clock::now() < deadline) {
                native.Poll(error);
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            CHECK(!native.Busy());
            CHECK(native.Error().empty());
            CHECK(native.store && native.store->count == 16);
            CHECK(native.store->relations_valid);
            CHECK(native.library && native.library->journal.size() == 9);
            CHECK(native.counters.series.size() == 2);
        }
#endif
        bool structured = false, relative = false;
        for (size_t i = 0; i < data->journal.size(); ++i) {
            cyi::TraceEvent e;
            CHECK(cyinsights::ReadLibraryJournal(*data, i, e, error));
            if (e.kind == cyi::Kind::Log) {
                CHECK(e.text == "message");
                CHECK(std::string(e.payload.begin(), e.payload.end()) == "{\"code\":7}");
                CHECK(data->types.at(e.type).stable_id == "org.test.integration");
                structured = true;
            }
            if (e.kind == cyi::Kind::GpuZone) {
                CHECK(e.end_ns - e.timestamp_ns == 100);
                relative = true;
            }
        }
        CHECK(structured && relative);
        Legacy10(trace, directory / "legacy-1.0.cytrace");
        CHECK(cyinsights::ExportLibraryTrace(directory / "legacy-1.0.cytrace", directory / "legacy-cache",
                                             data, counters, error));
        CHECK(data->summary.version_minor == 0 && data->summary.extended_events == 0);
        CHECK(data->summary.complete && data->journal.size() == 9);
        Cache(directory / "legacy-cache/timing.cynt", 12, 4);

        // Logical nesting survives suspension, unrelated work and a change of OS thread.
        config.file = (directory / "coroutines.cytrace").u8string();
        CHECK(session.Start(config, error));
        const cyi::GpuQueue track_gpu{"Graphics", true, 0, cyi::NowNs()};
        const auto *parent_site = cyi::MakeSite("Script Update", "script.vm", 10, "Lua");
        const auto *child_site = cyi::MakeSite("Script Update", "script.vm", 11, "Bindings");
        CHECK(parent_site && child_site && parent_site != child_site);
        auto *first = cyi::TrackCreate("Same name");
        auto *second = cyi::TrackCreate("Same name");
        CHECK(first && second);
        CYI_THREAD_NAME("GameThread");
        CYI_FRAME_BEGIN(0);
        {
            CYI_SCOPE("physical host");
            CHECK(cyi::TrackEnter(first));
            auto parent = cyi::ScopeBegin(parent_site);
            auto child = cyi::ScopeBegin(child_site);
            cyi::TrackLeave(first);
            CHECK(cyi::TrackEnter(second));
            auto other = cyi::ScopeBegin(parent_site);
            CHECK(!cyi::TrackEnter(second)); // A diagnostic with no Site must remain displayable.
            const auto abandoned = cyi::ScopeBegin(child_site);
            (void)abandoned;
            cyi::ScopeEnd(other);
            cyi::TrackLeave(second);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            bool resumed = false;
            std::thread worker([&] {
                CYI_THREAD_NAME("Worker");
                resumed = cyi::TrackEnter(first);
                if (resumed) {
                    cyi::ScopeEnd(child);
                    cyi::ScopeEnd(parent);
                    cyi::TrackLeave(first);
                }
            });
            worker.join();
            CHECK(resumed);
        }
        CYI_GPU_ZONE("Track GPU", track_gpu, 0, 0, 100);
        CYI_FRAME_END();
        cyi::TrackDestroy(first);
        cyi::TrackDestroy(second);
        session.Stop();
        CHECK(session.Read().dropped == 0);
        CHECK(cyinsights::ExportLibraryTrace(fs::u8path(config.file), directory / "coroutine-cache",
                                             data, counters, error));
        CHECK(data->summary.complete && data->summary.version_minor == 1);
        CHECK(data->summary.scope_errors == 2 && data->tracks.size() == 2);
        CHECK(data->journal.size() == 8);
        Cache(directory / "coroutine-cache/timing.cynt", 5, 1);
        uint64_t parent_scope = 0, child_parent = 0;
        size_t scopes = 0, runs = 0, errors = 0, suspended = 0;
        std::set<std::string> categories;
        for (size_t i = 0; i < data->journal.size(); ++i) {
            cyi::TraceEvent event;
            CHECK(cyinsights::ReadLibraryJournal(*data, i, event, error));
            CHECK(event.sequence != 0);
            if (event.kind == cyi::Kind::Scope) {
                ++scopes;
                CHECK(event.track && event.scope && event.end_ns >= event.timestamp_ns);
                categories.insert(data->sites.at(event.site).category);
                if (event.suspended_ns) {
                    ++suspended;
                    CHECK(event.suspended_ns <= event.end_ns - event.timestamp_ns);
                    if (event.depth == 0)
                        parent_scope = event.scope;
                    else
                        child_parent = event.parent;
                }
            } else if (event.kind == cyi::Kind::TrackRun) {
                ++runs;
                CHECK(event.track && event.end_ns >= event.timestamp_ns);
            } else if (event.kind == cyi::Kind::ScopeError) {
                ++errors;
                CHECK(!event.text.empty());
                if (event.ErrorCode() == cyi::ScopeErrorCode::TrackBusy)
                    CHECK(event.site == 0 && event.ErrorCount() == 0);
                else {
                    CHECK(event.ErrorCode() == cyi::ScopeErrorCode::UnclosedChildren);
                    CHECK(event.site != 0 && event.ErrorCount() == 1);
                }
            }
        }
        CHECK(scopes == 3 && runs == 3 && errors == 2 && suspended == 2);
        CHECK(parent_scope && parent_scope == child_parent);
        CHECK(categories == std::set<std::string>({"Lua", "Bindings"}));
#ifdef CYI_TEST_NATIVE
        {
            cyinsights::NativeTrace native;
            CHECK(native.Start({}, fs::u8path(config.file), directory / "native-coroutines", error, true));
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
            while (native.Busy() && std::chrono::steady_clock::now() < deadline) {
                native.Poll(error);
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            CHECK(!native.Busy() && native.Error().empty());
            CHECK(native.store && native.store->count == 6 && native.store->relations_valid);
            std::set<uint64_t> ids;
            size_t logical = 0;
            for (const auto &track : native.store->tracks) {
                CHECK(ids.insert(track.id).second);
                if (track.name.rfind("Coroutine / ", 0) == 0) {
                    ++logical;
                    CHECK(track.name.find("[wall time]") != std::string::npos);
                    CHECK(cyinsights::DiagnosticDomain(track.name) == cyinsights::FrameDomain::Other);
                }
            }
            CHECK(logical == 2);
            CHECK(native.library && native.library->summary.scope_errors == 2);
        }
#endif
        // Force multiple sorting runs and a nested scope that completes last.
        config.file = (directory / "large.cytrace").u8string();
        config.max_threads = 1;
        config.events_per_thread = 2048;
        CHECK(session.Start(config, error));
        {
            CYI_SCOPE("large parent");
            for (int i = 0; i < large_count; ++i) {
                {
                    CYI_SCOPE("many");
                }
                if (i % 512 == 0)
                    session.Pump();
            }
        }
        session.Stop();
        CHECK(session.Read().dropped == 0);
        CHECK(cyinsights::ExportLibraryTrace(fs::u8path(config.file), directory / "large-cache", data,
                                             counters, error));
        Cache(directory / "large-cache" / "timing.cynt", static_cast<uint64_t>(large_count) + 1, 0);
        CHECK(!cyinsights::ExportLibraryTrace(trace, directory / "cancel", data, counters, error,
                                              [] { return true; }));
        CHECK(error == "Analysis cancelled");
        std::cout << checks << " import checks passed\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
