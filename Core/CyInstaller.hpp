// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#pragma once
#include <CyGPUInspectorCore/Json.hpp>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

namespace cyinsights::installer {
namespace fs=std::filesystem;
inline constexpr const char* AppId="mrmybal.cyinsights";
struct Installation {
    fs::path root;
    bool managed=false;
    std::string message;
    bool portable=false;
};
Installation Inspect(const fs::path& root);
struct Result {
    int code=-1;
    cygi::Json data;
    std::string message;
    bool Success() const {return code==0;}
    bool Available() const {return code==100||code==102;}
};
// Parse the last result event, not an arbitrary progress/log line or exit code alone.
Result ParseResult(int exit_code,const std::string& json_lines);
Result Run(const Installation& installation,const std::vector<std::wstring>& args,
           const std::atomic_bool& cancel,std::chrono::milliseconds timeout=std::chrono::seconds(90));
// Native windows are tracked so checks, startup and update windows never overlap.
class Window {
public:
    ~Window();
    bool Running();
    bool Open(const Installation&,bool rollback,const fs::path& session,std::string& error);
private:
    void* process_=nullptr;
};
void SaveSession(const fs::path& file,const std::vector<fs::path>& paths);
std::vector<fs::path> ReadSession(const fs::path& file);
std::wstring Quote(const std::wstring& value);
}
