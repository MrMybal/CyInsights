// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "CyInstaller.hpp"
#include <Windows.h>
#include <shellapi.h>
#include <fstream>
#include <iostream>
using namespace cyinsights::installer;
namespace {
int checks=0;
void Check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
}
int wmain(int count,wchar_t** args){
    // Exercise the real adapter against real engine-created installations in E2E.
    if(count>2){auto install=Inspect(args[1]);std::vector<std::wstring> command;for(int i=2;i<count;++i)command.push_back(args[i]);std::atomic_bool cancel=false;auto r=Run(install,command,cancel);std::cout<<r.data.Write(-1)<<'\n'<<r.message<<'\n';return r.code;}
    try {
        auto result=ParseResult(100,"{\"type\":\"log\",\"message\":\"check\"}\n{\"type\":\"result\",\"code\":100,\"status\":\"available\"}\n");
        Check(result.Available()&&result.message=="available","available result");
        Check(ParseResult(102,"{\"type\":\"result\",\"code\":102}").Available(),"downloaded result");
        Check(ParseResult(103,"{\"type\":\"result\",\"code\":103}").code==103,"startup rollback");
        Check(ParseResult(0,"{\"type\":\"progress\",\"code\":0}").code==-1,"missing result is an error");
        Check(ParseResult(0,"{\"type\":\"result\",\"code\":4}").code==-1,"mismatched process code");
        Check(ParseResult(0,"{\"type\":\"result\",\"code\":0.5}").code==-1,"invalid fractional result code");
        Check(ParseResult(4,"{\"type\":\"result\",\"code\":4,\"message\":\"bad signature\"}").message=="bad signature","engine error retained");
        Check(ParseResult(5,"{\"type\":\"result\",\"code\":0}\n{\"type\":\"result\",\"code\":5,\"message\":\"offline\"}").code==5,"last result wins");
        for(auto value:{std::wstring(),std::wstring(L"with space\\"),std::wstring(L"quote\"middle"),std::wstring(L"C:\\réglages\\capture.csv")}) {
            auto line=L"app.exe "+Quote(value);int n=0;auto parsed=CommandLineToArgvW(line.c_str(),&n);
            Check(parsed&&n==2&&parsed[1]==value,"Windows argument quoting");LocalFree(parsed);
        }
        auto root=fs::temp_directory_path()/(L"CyInstallerAdapter-"+std::to_wstring(GetCurrentProcessId()));fs::create_directories(root);
        Check(!Inspect(root).managed,"development build is unmanaged");fs::create_directories(root/L"_cyinstall");
        Check(!Inspect(root).managed,"incomplete install cannot fall back");
        auto capture=root/L"capture é.csv";std::ofstream(capture)<<"capture";
        auto file=root/L"session.json";SaveSession(file,{capture,fs::path(L"relative.csv")});
        auto paths=ReadSession(file);Check(paths.size()==1&&paths[0]==capture,"preserved Unicode absolute capture paths");
        fs::remove(capture);Check(ReadSession(file).empty(),"missing captures do not break startup");
        fs::remove(file);fs::remove(root/L"_cyinstall");fs::remove(root);
        std::cout<<checks<<" CyInstaller adapter checks passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
