// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#pragma once
#include "CounterModel.hpp"
#include <CyInsightLib/Trace.hpp>
#include <functional>
#include <map>
#include <memory>
namespace cyinsights {
struct LibraryJournalIndex {
    uint64_t offset = 0, time_ns = 0, end_ns = 0, site = 0, type = 0, queue = 0, frame = cyi::NoFrame;
    uint64_t track = 0, suspended_ns = 0, sequence = 0, scope = 0, parent = 0;
    uint32_t thread = 0, depth = 0;
    cyi::Kind kind{};
    uint16_t flags = 0;
    cyi::Level level{};
    cyi::Number value;
};
struct LibraryTraceData {
    cyi::TraceSummary summary;
    std::map<uint64_t, cyi::SiteInfo> sites;
    std::map<uint64_t, cyi::TypeInfo> types;
    std::map<uint64_t, cyi::QueueInfo> queues;
    std::map<uint64_t, cyi::TrackInfo> tracks;
    std::map<uint32_t, std::string> threads;
    std::vector<LibraryJournalIndex> journal;
    std::filesystem::path journal_file;
    std::string warning;
};
// Converts the capture in streaming passes. Scope sorting uses bounded runs on
// disk so the existing paged timing index receives chronological, nested input.
bool ExportLibraryTrace(const std::filesystem::path &source, const std::filesystem::path &cache,
                        std::shared_ptr<LibraryTraceData> &data, CounterModel &counters, std::string &error,
                        const std::function<bool()> &cancelled = {});
bool ReadLibraryJournal(const LibraryTraceData &, size_t index, cyi::TraceEvent &, std::string &error);
} // namespace cyinsights
