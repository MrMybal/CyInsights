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
