// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "LibraryTrace.hpp"
#include "../Tools/NativeTiming/Format.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <queue>
#include <set>
#include <stdexcept>
namespace cyinsights {
namespace {
template <class T> void Write(std::ostream &out, const T &v) {
    out.write(reinterpret_cast<const char *>(&v), sizeof(v));
    if (!out)
        throw std::runtime_error("Cannot write CyInsightLib import cache");
}
void Text(std::ostream &out, const std::string &text) {
    if (text.size() > UINT32_MAX)
        throw std::runtime_error("Metadata too long");
    Write(out, static_cast<uint32_t>(text.size()));
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
}
bool Less(const cynt::Event &a, const cynt::Event &b) {
    if (a.start != b.start)
        return a.start < b.start;
    if (a.depth != b.depth)
        return a.depth < b.depth;
    return a.end > b.end;
}
enum class LaneKind { Thread, Logical, Gpu };
struct TimingLane {
    uint64_t id = 0, source = 0, count = 0;
    LaneKind kind = LaneKind::Thread;
    std::string name;
    std::vector<cynt::Event> buffer;
    std::vector<std::filesystem::path> runs;
};
struct Import : cyi::TraceVisitor {
    std::filesystem::path cache;
    LibraryTraceData &data;
    CounterModel &counters;
    std::function<bool()> cancelled;
    std::map<uint64_t, uint32_t> timers, metrics;
    std::set<uint64_t> wall_sites;
    std::map<std::pair<LaneKind, uint64_t>, TimingLane> tracks;
    uint64_t next_synthetic_lane = uint64_t{1} << 32;
    std::vector<cynt::Frame> frames;
    uint64_t current_frame = cyi::NoFrame;
    double frame_start = 0;
    size_t buffered = 0;
    std::ofstream journal;
    Import(const std::filesystem::path &c, LibraryTraceData &d, CounterModel &m, std::function<bool()> cancel)
        : cache(c), data(d), counters(m), cancelled(std::move(cancel)) {
        data.journal_file = cache / "library-journal.cache";
        journal.open(data.journal_file, std::ios::binary | std::ios::trunc);
        if (!journal)
            throw std::runtime_error("Cannot create event journal cache");
    }
    void Check() {
        if (cancelled && cancelled())
            throw std::runtime_error("Analysis cancelled");
    }
    void Site(const cyi::SiteInfo &s) override {
        data.sites.insert_or_assign(s.id, s);
        timers.emplace(s.id, static_cast<uint32_t>(timers.size()));
    }
    void Type(const cyi::TypeInfo &t) override { data.types.emplace(t.id, t); }
    void Queue(const cyi::QueueInfo &q) override { data.queues.emplace(q.id, q); }
    void Track(const cyi::TrackInfo &t) override { data.tracks.insert_or_assign(t.id, t); }
    void Flush(TimingLane &track) {
        if (track.buffer.empty())
            return;
        Check();
        std::sort(track.buffer.begin(), track.buffer.end(), Less);
        auto path = cache / ("library-sort-" + std::to_string(track.id) + "-" +
                             std::to_string(track.runs.size()) + ".cache");
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out)
            throw std::runtime_error("Cannot create timing sort run");
        out.write(reinterpret_cast<const char *>(track.buffer.data()),
                  static_cast<std::streamsize>(track.buffer.size() * sizeof(cynt::Event)));
        out.close();
        if (!out)
            throw std::runtime_error("Cannot finish timing sort run");
        track.runs.push_back(path);
        buffered -= track.buffer.size();
        std::vector<cynt::Event>().swap(track.buffer);
    }
    uint64_t Merge(const std::vector<std::filesystem::path> &paths, std::ostream &out) {
        struct Item {
            cynt::Event event;
            size_t run;
        };
        auto greater = [](const Item &a, const Item &b) { return Less(b.event, a.event); };
        std::priority_queue<Item, std::vector<Item>, decltype(greater)> heap(greater);
        std::vector<std::ifstream> inputs(paths.size());
        for (size_t i = 0; i < inputs.size(); ++i) {
            inputs[i].open(paths[i], std::ios::binary);
            cynt::Event e;
            if (inputs[i].read(reinterpret_cast<char *>(&e), sizeof(e)))
                heap.push({e, i});
            else
                throw std::runtime_error("Cannot read timing sort run");
        }
        uint64_t written = 0;
        while (!heap.empty()) {
            if (written % 4096 == 0)
                Check();
            auto next = heap.top();
            heap.pop();
            Write(out, next.event);
            ++written;
            cynt::Event e;
            auto &input = inputs[next.run];
            if (input.read(reinterpret_cast<char *>(&e), sizeof(e)))
                heap.push({e, next.run});
            else if (!input.eof() || input.gcount())
                throw std::runtime_error("Truncated timing sort run");
        }
        return written;
    }
    void CompactRuns(TimingLane &track) {
        size_t pass = 0;
        while (track.runs.size() > 32) {
            std::vector<std::filesystem::path> next;
            for (size_t start = 0; start < track.runs.size(); start += 32) {
                std::vector<std::filesystem::path> group(
                    track.runs.begin() + start, track.runs.begin() + std::min(start + 32, track.runs.size()));
                auto path = cache / ("library-merge-" + std::to_string(track.id) + "-" +
                                     std::to_string(pass) + "-" + std::to_string(start) + ".cache");
                std::ofstream out(path, std::ios::binary | std::ios::trunc);
                Merge(group, out);
                out.close();
                if (!out)
                    throw std::runtime_error("Cannot compact timing sort runs");
                next.push_back(path);
                for (const auto &old : group) {
                    std::error_code ec;
                    std::filesystem::remove(old, ec);
                }
            }
            track.runs = std::move(next);
            ++pass;
        }
    }
    void Event(const cyi::TraceEvent &e) override {
        Check();
        if (e.kind == cyi::Kind::Scope && e.track)
            wall_sites.insert(e.site);
        const auto time = static_cast<double>(e.timestamp_ns) * 1e-9;
        if (e.kind == cyi::Kind::ThreadName)
            data.threads[e.thread] = e.text;
        if (e.kind == cyi::Kind::Scope || (e.kind == cyi::Kind::GpuZone && !(e.flags & cyi::UnalignedGpu))) {
            const auto kind = e.kind == cyi::Kind::GpuZone ? LaneKind::Gpu
                              : e.track ? LaneKind::Logical : LaneKind::Thread;
            const auto source = kind == LaneKind::Gpu ? e.queue
                                : kind == LaneKind::Logical ? e.track : e.thread;
            auto [lane, inserted] = tracks.try_emplace({kind, source});
            auto &track = lane->second;
            if (inserted) {
                track.kind = kind;
                track.source = source;
                // Thread IDs are u32; synthetic lanes use a disjoint namespace.
                track.id = kind == LaneKind::Thread ? source : next_synthetic_lane++;
            }
            track.buffer.push_back(
                {time, static_cast<double>(e.end_ns) * 1e-9, timers.at(e.site), e.depth, 0, 0});
            ++track.count;
            ++buffered;
            if (track.buffer.size() >= 32768)
                Flush(track);
            if (buffered >= 65536)
                for (auto &t : tracks)
                    Flush(t.second);
        } else if (e.kind == cyi::Kind::FrameBegin) {
            if (current_frame != cyi::NoFrame)
                frames.push_back({frame_start, time, current_frame, 0, 0});
            current_frame = e.frame;
            frame_start = time;
        } else if (e.kind == cyi::Kind::FrameEnd) {
            if (current_frame == e.frame) {
                frames.push_back({frame_start, time, current_frame, 0, 0});
                current_frame = cyi::NoFrame;
            }
        } else if (e.kind == cyi::Kind::CounterAdd || e.kind == cyi::Kind::CounterSet ||
                   e.kind == cyi::Kind::Value) {
            if (!metrics.count(e.site)) {
                const auto &site = data.sites.at(e.site);
                CounterSeries c;
                c.id = static_cast<uint32_t>(metrics.size() + 1);
                c.name = site.name;
                c.unit = site.unit;
                c.group = "CyInsightLib";
                c.floating = e.value.type == cyi::NumericType::Double;
                c.unsigned_values = e.value.type == cyi::NumericType::UInt64;
                metrics.emplace(e.site, static_cast<uint32_t>(counters.series.size()));
                counters.series.push_back(std::move(c));
            }
            auto &series = counters.series[metrics.at(e.site)];
            CounterSample sample;
            sample.time = time;
            // Samples are sorted and additive deltas accumulated in Finish.
            if (series.floating) {
                sample.real = e.value.AsReal();
                sample.valid = std::isfinite(sample.real);
            } else
                std::memcpy(&sample.integer, &e.value.bits, 8);
            series.samples.push_back(sample);
            metric_kinds[e.site].push_back({e.kind, e.thread, e.sequence, e.MetricOrder()});
        }
        if (e.kind == cyi::Kind::Marker || e.kind == cyi::Kind::Log || e.kind == cyi::Kind::Custom ||
            e.kind == cyi::Kind::TrackRun || e.kind == cyi::Kind::ScopeError ||
            (e.kind == cyi::Kind::Scope && e.track) ||
            (e.kind == cyi::Kind::GpuZone && (e.flags & cyi::UnalignedGpu))) {
            LibraryJournalIndex index;
            index.offset = static_cast<uint64_t>(journal.tellp());
            index.time_ns = e.timestamp_ns;
            index.end_ns = e.end_ns;
            index.site = e.site;
            index.type = e.type;
            index.queue = e.queue;
            index.frame = e.frame;
            index.thread = e.thread;
            index.track = e.track;
            index.suspended_ns = e.suspended_ns;
            index.sequence = e.sequence;
            index.scope = e.scope;
            index.parent = e.parent;
            index.depth = e.depth;
            index.value = e.value;
            index.kind = e.kind;
            index.flags = e.flags;
            index.level = e.level;
            Text(journal, e.text);
            Write(journal, static_cast<uint32_t>(e.payload.size()));
            if (!e.payload.empty())
                journal.write(reinterpret_cast<const char *>(e.payload.data()),
                              static_cast<std::streamsize>(e.payload.size()));
            if (!journal)
                throw std::runtime_error("Cannot write event journal");
            data.journal.push_back(index);
        }
    }
    struct MetricOrder {
        cyi::Kind kind;
        uint32_t thread;
        uint64_t sequence, order;
    };
    std::map<uint64_t, std::vector<MetricOrder>> metric_kinds;
    void Finish() {
        journal.close();
        if (!journal)
            throw std::runtime_error("Cannot close journal cache");
        if (current_frame != cyi::NoFrame)
            frames.push_back({frame_start, INFINITY, current_frame, 0, 0});
        for (auto &metric : metrics) {
            auto &series = counters.series[metric.second];
            auto &kinds = metric_kinds.at(metric.first);
            std::vector<size_t> order(series.samples.size());
            for (size_t i = 0; i < order.size(); ++i)
                order[i] = i;
            std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
                const auto ta = series.samples[a].time, tb = series.samples[b].time;
                if (ta != tb)
                    return ta < tb;
                if (kinds[a].order != kinds[b].order)
                    return kinds[a].order < kinds[b].order;
                if (kinds[a].thread != kinds[b].thread)
                    return kinds[a].thread < kinds[b].thread;
                return kinds[a].sequence < kinds[b].sequence;
            });
            std::vector<CounterSample> sorted;
            sorted.reserve(order.size());
            uint64_t value = 0;
            for (auto i : order) {
                auto sample = series.samples[i];
                uint64_t bits = 0;
                std::memcpy(&bits, &sample.integer, 8);
                if (kinds[i].kind == cyi::Kind::CounterAdd) {
                    value += bits;
                    std::memcpy(&sample.integer, &value, 8);
                } else
                    value = bits;
                sorted.push_back(sample);
            }
            series.samples = std::move(sorted);
        }
        counters.Index();
        std::ofstream out(cache / "timing.cynt", std::ios::binary | std::ios::trunc);
        if (!out)
            throw std::runtime_error("Cannot create timing cache");
        out.write(cynt::magic, 8);
        Write(out, static_cast<uint32_t>(data.sites.size()));
        // Dictionary order matches the indices assigned when definitions arrived.
        std::vector<const cyi::SiteInfo *> ordered(timers.size());
        for (const auto &site : data.sites)
            ordered[timers.at(site.first)] = &site.second;
        for (auto *s : ordered) {
            Write(out, s->id);
            Text(out, s->name + (wall_sites.count(s->id) ? " [wall time]" : ""));
        }
        Write(out, static_cast<uint32_t>(tracks.size()));
        uint64_t count = 0;
        for (auto &item : tracks) {
            Check();
            auto &track = item.second;
            if (track.kind == LaneKind::Gpu)
                track.name = "GPU / " + data.queues.at(track.source).name;
            else if (track.kind == LaneKind::Logical)
                track.name = "Coroutine / " + data.tracks.at(track.source).name + " [wall time]";
            else {
                auto name = data.threads.find(static_cast<uint32_t>(track.source));
                track.name = name == data.threads.end() ? "Thread " + std::to_string(track.source) : name->second;
            }
            Write(out, track.id);
            Text(out, track.name);
            Write(out, track.count);
            count += track.count;
            if (track.runs.empty()) {
                std::sort(track.buffer.begin(), track.buffer.end(), Less);
                for (const auto &event : track.buffer)
                    Write(out, event);
            } else {
                Flush(track);
                CompactRuns(track);
                const auto written = Merge(track.runs, out);
                if (written != track.count)
                    throw std::runtime_error("Inconsistent timing sort counts");
                for (const auto &path : track.runs) {
                    std::error_code ec;
                    std::filesystem::remove(path, ec);
                }
            }
        }
        Write(out, static_cast<uint64_t>(frames.size()));
        for (const auto &f : frames)
            Write(out, f);
        count += frames.size();
        out.write(cynt::footer, 8);
        Write(out, count);
        out.close();
        if (!out)
            throw std::runtime_error("Cannot finish timing cache");
        std::stable_sort(data.journal.begin(), data.journal.end(), [](const auto &a, const auto &b) {
            const bool agpu = (a.flags & cyi::UnalignedGpu) != 0, bgpu = (b.flags & cyi::UnalignedGpu) != 0;
            if (agpu != bgpu)
                return !agpu;
            if (agpu && a.queue != b.queue)
                return a.queue < b.queue;
            return a.time_ns < b.time_ns;
        });
    }
};
} // namespace
bool ExportLibraryTrace(const std::filesystem::path &source, const std::filesystem::path &cache,
                        std::shared_ptr<LibraryTraceData> &output, CounterModel &counters, std::string &error,
                        const std::function<bool()> &cancelled) {
    try {
        std::filesystem::create_directories(cache);
        auto data = std::make_shared<LibraryTraceData>();
        CounterModel next;
        Import importer(cache, *data, next, cancelled);
        if (!cyi::ReadTrace(source.u8string(), importer, data->summary, error, true, cancelled))
            return false;
        importer.Finish();
        data->warning = data->summary.warning;
        if (data->summary.dropped)
            data->warning += " Recorded losses: " + std::to_string(data->summary.dropped) + " events.";
        if (!data->tracks.empty())
            data->warning += " Coroutine lanes show wall time including suspension, not CPU execution time;"
                             " track runs and suspension details are in the journal.";
        if (data->summary.scope_errors)
            data->warning += " Scope/track errors: " + std::to_string(data->summary.scope_errors) + ".";
        for (const auto &q : data->queues)
            if (!q.second.calibrated)
                data->warning += " GPU queue '" + q.second.name +
                                 "' has no CPU clock calibration; durations are listed in the journal.";
        counters = std::move(next);
        output = std::move(data);
        return true;
    } catch (const std::exception &e) {
        error = e.what();
        return false;
    }
}
bool ReadLibraryJournal(const LibraryTraceData &data, size_t index, cyi::TraceEvent &event,
                        std::string &error) {
    try {
        const auto &v = data.journal.at(index);
        event = {};
        event.kind = v.kind;
        event.flags = v.flags;
        event.thread = v.thread;
        event.track = v.track;
        event.suspended_ns = v.suspended_ns;
        event.sequence = v.sequence;
        event.scope = v.scope;
        event.parent = v.parent;
        event.depth = v.depth;
        event.value = v.value;
        event.timestamp_ns = v.time_ns;
        event.end_ns = v.end_ns;
        event.site = v.site;
        event.type = v.type;
        event.queue = v.queue;
        event.frame = v.frame;
        event.level = v.level;
        std::ifstream in(data.journal_file, std::ios::binary);
        in.seekg(static_cast<std::streamoff>(v.offset));
        auto size = [&]() {
            uint32_t n = 0;
            if (!in.read(reinterpret_cast<char *>(&n), 4) || n > 16 * 1024 * 1024)
                throw std::runtime_error("Invalid journal cache");
            return n;
        };
        auto n = size();
        event.text.resize(n);
        if (n && !in.read(&event.text[0], n))
            throw std::runtime_error("Truncated journal text");
        n = size();
        event.payload.resize(n);
        if (n && !in.read(reinterpret_cast<char *>(event.payload.data()), n))
            throw std::runtime_error("Truncated journal payload");
        return true;
    } catch (const std::exception &e) {
        error = e.what();
        return false;
    }
}
} // namespace cyinsights
