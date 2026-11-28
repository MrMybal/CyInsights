// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "AppPaths.hpp"
#include <CyGPUInspectorCore/Json.hpp>
#include <fstream>
namespace cyinsights {
std::filesystem::path UserDataDirectory() {
    auto app=ExecutableDirectory();
    // Use the engine's resolved contract. It keeps the existing installed
    // profile so legacy preferences and AI history do not move.
    auto receipt=app/L"_cyinstall/app-install.json";
    std::error_code error;
    if(std::filesystem::is_regular_file(receipt,error)&&std::filesystem::file_size(receipt,error)<1024*1024){
        std::ifstream in(receipt,std::ios::binary);std::string text((std::istreambuf_iterator<char>(in)),{});cygi::Json data;
        if(cygi::Json::Parse(text,data)&&data["app_id"].AsString()=="mrmybal.cyinsights"){
            auto config=std::filesystem::u8path(data["paths"]["config"].AsString());
            if(data["portable"].AsBool()) {
                auto marker=app/L"_cyinstall/portable.json";
                std::ifstream input(marker,std::ios::binary);std::string raw((std::istreambuf_iterator<char>(input)),{});cygi::Json portable;
                if(data["install_dir"].AsString()!="."||!cygi::Json::Parse(raw,portable)||
                   portable["portable_format"].AsNumber()!=1||portable["app_id"].AsString()!="mrmybal.cyinsights")
                    throw std::runtime_error("Invalid CyInstaller portable identity");
                return ResolvePortableDataPath(app,config);
            }
            if(config.is_absolute())return config;
        }
    }
    wchar_t local[32768]{};auto length=GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);
    return ResolveUserDataDirectory(app,length&&length<32768?std::filesystem::path(local):std::filesystem::path());
}
}
