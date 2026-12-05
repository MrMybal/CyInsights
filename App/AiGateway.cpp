// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "AiGateway.hpp"
#include <cymcp/insight.hpp>
#if CYMCP_HAS_CODE_MODE
#include <cymcp/code_mode.hpp>
#endif
#include <fstream>
#include <map>

namespace cyinsights {
using J = cymcp::Json;
std::string QualifiedAiName(const std::string& name) {
    if (name.find('.') != std::string::npos) return name;
    static const std::map<std::string, std::string> groups = {
        {"get_state","app"},{"get_capabilities","app"},{"get_metadata","app"},
        {"open_trace","app"},{"cancel_loading","app"},{"get_analysis_guide","analysis"},
        {"set_range","view"},{"filter_function","view"},{"show_histogram","view"},
        {"publish_finding","view"},{"focus_view","view"},{"pin_counter","view"},
        {"list_threads","timing"},{"list_functions","timing"},{"hotspots","timing"},
        {"histogram","timing"},{"query_frames","timing"},{"query_scopes","timing"},
        {"query_frame_stats","timing"},{"detect_issues","analysis"},
        {"query_vulkan_passes","gpu"},{"query_gpu","gpu"},
        {"load_tasks","tasks"},{"query_tasks","tasks"},{"query_relations","tasks"},
        {"query_task_links","tasks"},{"list_counters","counters"},
        {"load_counters","counters"},{"query_counters","counters"},
        {"load_activities","activities"},{"list_activity_lanes","activities"},
        {"query_activities","activities"},{"open_comparison","comparison"},
        {"query_comparison","comparison"},{"read_resource","resources"},
        {"grep_resources","resources"}
    };
    if (name.starts_with("capture_")) return "capture." + name;
    if (name.starts_with("job_")) return "jobs." + name;
    auto it = groups.find(name);
    return (it == groups.end() ? "app" : it->second) + std::string(".") + name;
}
std::shared_ptr<cymcp::Registry> CategorizedAiRegistry(std::shared_ptr<const cymcp::Registry> original) {
    auto result = std::make_shared<cymcp::Registry>(cymcp::Policy::allow_all());
    for (const auto& d : original->describe()) {
        auto name = d.at("name").get<std::string>();
        result->add({QualifiedAiName(name), d.at("description"), d.at("inputSchema"),
            d.value("outputSchema", J::object()),
            d.value("annotations", J::object()).value("readOnlyHint", false),
            [original,name](const J& p, const cymcp::CallContext& c) { return original->invoke(name,p,c); }});
    }
    return result;
}
namespace {
std::string FileUri(const std::filesystem::path& path) {
    auto s = std::filesystem::absolute(path).generic_u8string();
    std::string out = "file://";
    if (s.empty() || s[0] != '/') out += '/';
    constexpr char hex[] = "0123456789ABCDEF";
    for (unsigned char ch : s) {
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '/' || ch == ':' || ch == '-' || ch == '_' || ch == '.' || ch == '~') out += char(ch);
        else { out += '%'; out += hex[ch >> 4]; out += hex[ch & 15]; }
    }
    return out;
}
void AddDocument(const std::shared_ptr<cymcp::ResourceRegistry>& resources,
    const std::filesystem::path& file, const char* uri, const char* name, const char* mime) {
    if (!std::filesystem::is_regular_file(file)) return;
    const auto path = std::filesystem::canonical(file);
    const auto size = std::filesystem::file_size(path);
    const auto stamp = std::filesystem::last_write_time(path);
    cymcp::Resource r; r.uri=uri; r.name=name; r.mime_type=mime; r.size=size;
    // Metadata only at registration. A changed installation requires a restart,
    // rather than mixing chunks from different versions of a manual.
    r.read=[file,path,size,stamp](size_t offset,size_t length,const cymcp::CallContext& c) {
        CYMCP_INSIGHT_SCOPE("CyInsights/ReadDocumentation");
        c.cancellation.check();
        if (std::filesystem::canonical(file)!=path || std::filesystem::file_size(path)!=size ||
            std::filesystem::last_write_time(path)!=stamp)
            throw cymcp::Error("ResourceChanged","Documentation changed; restart the application connection");
        std::ifstream in(path,std::ios::binary);
        if (!in) throw cymcp::Error("NotFound","Documentation is unavailable");
        const auto count=std::min(length,size_t(size-std::min<uintmax_t>(offset,size)));
        std::string bytes(count,'\0'); in.seekg(std::streamoff(offset)); in.read(bytes.data(),std::streamsize(count));
        if (size_t(in.gcount())!=count) throw cymcp::Error("ResourceChanged","Documentation read was incomplete");
        c.cancellation.check(); return bytes;
    };
    resources->replace(std::move(r));
}
}
cymcp::ToolGatewayOptions AiGatewayOptions(const J& config,const std::filesystem::path& directory,
    const std::shared_ptr<cymcp::ResourceRegistry>& resources) {
    cymcp::ToolGatewayOptions options;
    if (!config.value("enabled",false)) return options;
    // Only these installed application documents become readable. Custom index
    // entries are links; they never grant arbitrary filesystem/network access.
    if (config.value("exposeResources",true)) {
        AddDocument(resources,directory/"DocAI.md","cyinsights://documentation/ai","CyInsights AI guide","text/markdown");
        AddDocument(resources,directory/"DocData"/"data.js","cyinsights://documentation/manual-data","CyDoc full manual text bundle","text/javascript");
        AddDocument(resources,directory/"DocData"/"manifest.json","cyinsights://documentation/manifest","CyDoc page index","application/json");
    }
    if (config.contains("entries")) {
        if (!config.at("entries").is_array()) throw cymcp::Error("InvalidOptions","documentation.entries must be an array");
        for (const auto& entry : config.at("entries")) {
            cymcp::DocumentationLink d; d.id=entry.at("id"); d.title=entry.at("title"); d.uri=entry.at("uri");
            d.kind=entry.value("kind","app"); d.format=entry.value("format","link");
            d.mime_type=entry.value("mimeType",""); d.description=entry.value("description","");
            d.language=entry.value("language",""); d.version=entry.value("version","");
            options.documentation.push_back(std::move(d));
        }
    } else {
        options.documentation = {
            {"ai-guide","CyInsights AI guide","cyinsights://documentation/ai","ai","markdown","text/markdown"},
            {"app-manual","CyInsights full CyDoc manual",FileUri(directory/"Documentation.html")+"#/en/overview","app","cydoc","text/html"},
            {"manual-data","Full manual text for agent reading and grep","cyinsights://documentation/manual-data","app","cydoc-data","text/javascript"},
            {"manual-index","CyDoc page index","cyinsights://documentation/manifest","app","json","application/json"}
        };
    }
    return options;
}
std::shared_ptr<const cymcp::Registry> MakeAiGateway(std::shared_ptr<const cymcp::Registry> registry,
    const cymcp::ToolGatewayOptions& options,const std::shared_ptr<cymcp::ResourceRegistry>& resources,bool code_mode) {
    auto categorized=CategorizedAiRegistry(std::move(registry));
    if (code_mode) {
#if CYMCP_HAS_CODE_MODE
        cymcp::CodeModeOptions code; code.gateway=options;
        return cymcp::CodeModeGateway(categorized,code,resources).tools();
#else
        throw cymcp::Error("Unsupported","Code Mode requires a build with CYMCP_BUILD_CODE_MODE=ON");
#endif
    }
    return cymcp::ToolGateway(categorized,options,resources).tools();
}
}
