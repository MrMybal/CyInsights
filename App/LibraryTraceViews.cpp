// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "Application.hpp"
#include <iomanip>
#include <sstream>
namespace cyinsights {
namespace {
std::string JournalName(const LibraryTraceData &data, const cyi::TraceEvent &event) {
    const auto site = data.sites.find(event.site);
    if (site != data.sites.end())
        return site->second.category.empty() ? site->second.name
            : site->second.category + " / " + site->second.name;
    const auto track = data.tracks.find(event.track);
    return track == data.tracks.end() ? "Scope / track" : track->second.name;
}
std::string JournalContext(const LibraryTraceData &data, const cyi::TraceEvent &event) {
    const auto thread = data.threads.find(event.thread);
    auto label = thread == data.threads.end() ? std::to_string(event.thread) : thread->second;
    const auto track = data.tracks.find(event.track);
    if (track != data.tracks.end())
        label += " / " + track->second.name;
    return label;
}
}
void Application::LibraryJournal() {
    ImGui::SetNextWindowSize(ImVec2(900, 600), ImGuiCond_FirstUseEver);
    if (!BeginView("Trace journal", &show_library_journal_)) {
        ImGui::End();
        return;
    }
    const auto &data = *native_.library;
    ImGui::Text("CyInsightLib | format 1.%u | %s | %llu events", data.summary.version_minor,
                data.summary.complete ? "closed capture" : "incomplete capture",
                static_cast<unsigned long long>(data.summary.events));
    if (data.summary.complete)
        ImGui::Text("Lost: %llu", static_cast<unsigned long long>(data.summary.dropped));
    else
        ImGui::TextUnformatted("Loss counts unavailable: completion record missing.");
    ImGui::Text("Logical tracks: %zu | Scope/track errors: %llu", data.tracks.size(),
                static_cast<unsigned long long>(data.summary.scope_errors));
    if (!data.warning.empty())
        ImGui::TextWrapped("%s", data.warning.c_str());
    const char *levels[] = {"Trace", "Debug", "Info", "Warning", "Error"};
    ImGui::TextDisabled(
        "Marks, logs, coroutine scopes/runs, errors and unaligned GPU zones. Double-click to locate events.");
    if (ImGui::BeginTable("library_journal", 5,
                          ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_Resizable,
                          ImVec2(0, ImGui::GetContentRegionAvail().y * .55f))) {
        ImGui::TableSetupColumn("Time (s)");
        ImGui::TableSetupColumn("Thread / logical track");
        ImGui::TableSetupColumn("Level / kind");
        ImGui::TableSetupColumn("Category / name");
        ImGui::TableSetupColumn("Message");
        ImGui::TableHeadersRow();
        ImGuiListClipper clip;
        clip.Begin(static_cast<int>(std::min<size_t>(data.journal.size(), INT_MAX)));
        while (clip.Step())
            for (int row = clip.DisplayStart; row < clip.DisplayEnd; ++row) {
                cyi::TraceEvent event;
                std::string error;
                if (!ReadLibraryJournal(data, static_cast<size_t>(row), event, error)) {
                    ImGui::TextWrapped("%s", error.c_str());
                    continue;
                }
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::PushID(row);
                const auto time = static_cast<double>(event.timestamp_ns) * 1e-9;
                const auto label =
                    (event.flags & cyi::UnalignedGpu) ? std::string("GPU clock") : std::to_string(time);
                if (ImGui::Selectable(label.c_str(), library_journal_selected_ == row,
                                      ImGuiSelectableFlags_SpanAllColumns |
                                          ImGuiSelectableFlags_AllowDoubleClick)) {
                    library_journal_selected_ = row;
                    if (ImGui::IsMouseDoubleClicked(0) && !(event.flags & cyi::UnalignedGpu)) {
                        view_start_ = std::max(0., time - .01);
                        view_end_ = std::max(time + .01, static_cast<double>(event.end_ns) * 1e-9 + .001);
                    }
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(JournalContext(data, event).c_str());
                ImGui::TableSetColumnIndex(2);
                ImGui::TextUnformatted(event.kind == cyi::Kind::Log
                                           ? levels[static_cast<unsigned>(event.level)]
                                       : event.kind == cyi::Kind::Marker  ? "Mark"
                                       : event.kind == cyi::Kind::GpuZone ? "GPU duration"
                                       : event.kind == cyi::Kind::Scope ? "Coroutine scope"
                                       : event.kind == cyi::Kind::TrackRun ? "Track run"
                                       : event.kind == cyi::Kind::ScopeError ? "Scope/track error"
                                                                          : "Custom");
                ImGui::TableSetColumnIndex(3);
                ImGui::TextUnformatted(JournalName(data, event).c_str());
                ImGui::TableSetColumnIndex(4);
                if (event.kind == cyi::Kind::GpuZone)
                    ImGui::Text("%.3f ms (unaligned)",
                                static_cast<double>(event.end_ns - event.timestamp_ns) * 1e-6);
                else if (event.kind == cyi::Kind::Scope || event.kind == cyi::Kind::TrackRun)
                    ImGui::Text("%.3f ms %s", static_cast<double>(event.end_ns - event.timestamp_ns) * 1e-6,
                                event.kind == cyi::Kind::Scope ? "wall time" : "run duration");
                else
                    ImGui::TextUnformatted(event.text.c_str());
                ImGui::PopID();
            }
        ImGui::EndTable();
    }
    if (library_journal_selected_ >= 0 &&
        static_cast<size_t>(library_journal_selected_) < data.journal.size()) {
        cyi::TraceEvent event;
        std::string error;
        if (ReadLibraryJournal(data, static_cast<size_t>(library_journal_selected_), event, error)) {
            ImGui::TextWrapped("%s | %s", JournalName(data, event).c_str(), JournalContext(data, event).c_str());
            const auto site = data.sites.find(event.site);
            if (site != data.sites.end())
                ImGui::TextWrapped("%s:%u", site->second.file.c_str(), site->second.line);
            if (event.kind == cyi::Kind::Scope || event.kind == cyi::Kind::TrackRun) {
                ImGui::Text("%s: %.3f ms", event.kind == cyi::Kind::Scope ? "Wall time" : "Run duration",
                            static_cast<double>(event.end_ns - event.timestamp_ns) * 1e-6);
                const auto label = event.kind == cyi::Kind::Scope ? "Suspended" : "Suspension before run";
                if (event.flags & cyi::UnknownSuspension)
                    ImGui::Text("%s: unavailable", label);
                else
                    ImGui::Text("%s: %.3f ms", label, static_cast<double>(event.suspended_ns) * 1e-6);
            }
            if (event.kind == cyi::Kind::ScopeError) {
                ImGui::Text("Error code: %u | Reported count: %llu", static_cast<unsigned>(event.ErrorCode()),
                            static_cast<unsigned long long>(event.ErrorCount()));
                ImGui::TextWrapped("%s", event.text.c_str());
            }
            if (event.flags & cyi::TextTruncated)
                ImGui::TextUnformatted("Message truncated by the producer.");
            if (event.type) {
                const auto &type = data.types.at(event.type);
                ImGui::TextWrapped("Type: %s | version %u | %s | %zu bytes", type.stable_id.c_str(),
                                   type.version, type.encoding.c_str(), event.payload.size());
                if (ImGui::TreeNode("Schema")) {
                    ImGui::TextWrapped("%s", type.schema.c_str());
                    ImGui::TreePop();
                }
                if (type.encoding == "application/json" || type.encoding.rfind("text/", 0) == 0) {
                    std::string text(event.payload.begin(), event.payload.end());
                    ImGui::TextWrapped("%s", text.c_str());
                }
                if (ImGui::TreeNode("Payload (hex, preserved bytes)")) {
                    std::ostringstream hex;
                    hex << std::hex << std::setfill('0');
                    for (size_t i = 0; i < event.payload.size(); ++i) {
                        hex << std::setw(2) << static_cast<unsigned>(event.payload[i])
                            << ((i + 1) % 16 ? ' ' : '\n');
                    }
                    ImGui::TextUnformatted(hex.str().c_str());
                    ImGui::TreePop();
                }
            }
        } else
            ImGui::TextWrapped("%s", error.c_str());
    }
    ImGui::End();
}
} // namespace cyinsights
