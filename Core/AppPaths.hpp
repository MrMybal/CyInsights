// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#pragma once
#include <Windows.h>
#include <filesystem>
#include <stdexcept>

namespace cyinsights {
// Resolve engine-created relative paths against this copy, including junctions.
inline std::filesystem::path ResolvePortableDataPath(const std::filesystem::path& root,
                                                    const std::filesystem::path& relative) {
    if(relative.empty()||relative.is_absolute()||relative.has_root_name()||relative.has_root_directory())
        throw std::runtime_error("Invalid portable data path");
    auto base=std::filesystem::weakly_canonical(root);
    auto target=std::filesystem::weakly_canonical(base/relative);
    auto within=target.lexically_relative(base);
    if(within.empty()||within.is_absolute()||*within.begin()==L"..")
        throw std::runtime_error("Portable data path leaves this application copy");
    return target;
}
inline std::filesystem::path ExecutableDirectory() {
    wchar_t path[32768]{};
    auto length=GetModuleFileNameW(nullptr,path,32768);
    if(!length||length>=32768)throw std::runtime_error("Application directory unavailable");
    return std::filesystem::path(path).parent_path();
}
inline std::filesystem::path ResolveUserDataDirectory(const std::filesystem::path& app,
                                                     const std::filesystem::path& local) {
    std::error_code error;
    if(std::filesystem::is_regular_file(app/L"cyinsights-portable.txt",error))return app/L"Data";
    if(!local.is_absolute())throw std::runtime_error("Windows local application data directory unavailable");
    return local/L"CyInsights";
}
std::filesystem::path UserDataDirectory();
inline std::filesystem::path LayoutFile() {
    auto file=UserDataDirectory()/L"CyInsights-layout-v2.ini";
    std::filesystem::create_directories(file.parent_path());
    // Preserve layouts from older ZIP releases, without replacing current settings.
    auto legacy=ExecutableDirectory()/file.filename();std::error_code error;
    if(!std::filesystem::exists(file,error)&&std::filesystem::is_regular_file(legacy,error))
        std::filesystem::copy_file(legacy,file,std::filesystem::copy_options::skip_existing,error);
    return file;
}
}
