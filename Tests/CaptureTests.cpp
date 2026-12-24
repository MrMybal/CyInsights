// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "Capture.hpp"
#include "CaptureCache.hpp"
#include <Windows.h>
#include <fstream>
#include <iostream>
#include <chrono>
#include <cmath>
namespace fs=std::filesystem;
int main(){
    int failures=0,checks=0;auto test=[&](bool ok,const char* name){++checks;if(!ok){++failures;std::cerr<<"FAIL: "<<name<<"\n";}};
    auto dir=fs::temp_directory_path()/("CyCaptureTests_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));fs::create_directories(dir/"input");
    std::ofstream(dir/"input/manifest.json")<<R"({"format":"cycapture","version":1,"session_id":"test","sources":[{"id":"unreal.trace","status":"measured","path":"trace.utrace"}]})";
    std::ofstream(dir/"input/trace.utrace",std::ios::binary)<<"trace payload\0preserved";
    std::string error;cyinsights::Capture capture;
    test(cyinsights::Pack(dir/"input",dir/"a.cycapture",error),"pack");
    test(cyinsights::Inspect(dir/"a.cycapture",capture,error)&&capture.entries.size()==2,"verify archive payloads");
    test(cyinsights::Extract(capture,dir/"extract",error),"extract to new directory");
    test(fs::file_size(dir/"input/trace.utrace")==fs::file_size(dir/"extract/trace.utrace"),"round trip payload size");
    test(!cyinsights::Extract(capture,dir/"extract",error),"refuse overwriting extraction");
    test(!cyinsights::Pack(dir/"input",dir/"a.cycapture",error),"refuse overwriting archive");
    test(!cyinsights::Pack(dir/"input",dir/"input/a.cycapture",error),"refuse writing inside staging");
    fs::copy_file(dir/"a.cycapture",dir/"corrupt.cycapture");{
        std::fstream f(dir/"corrupt.cycapture",std::ios::binary|std::ios::in|std::ios::out);f.seekp(-1,std::ios::end);f.put('X');}
    test(!cyinsights::Inspect(dir/"corrupt.cycapture",capture,error),"checksum catches corruption");
    fs::copy_file(dir/"a.cycapture",dir/"truncated.cycapture");fs::resize_file(dir/"truncated.cycapture",32);
    test(!cyinsights::Inspect(dir/"truncated.cycapture",capture,error),"truncated header");
    fs::create_directory(dir/"invalid");
    std::ofstream(dir/"invalid/manifest.json")<<R"({"format":"cycapture","version":1,"session_id":"test","sources":[{"id":"meta.quest.gpu","status":"invalid"}]})";
    test(!cyinsights::Pack(dir/"invalid",dir/"invalid.cycapture",error)&&error=="Every source needs an id and measured/derived/unavailable status","Packaging retains the manifest validation reason without a dangling error pointer");
    cygi::Json manifest;cygi::Json::Parse(R"({"format":"cycapture","version":2,"session_id":"test","sources":[]})",manifest);
    test(!cyinsights::ValidateManifest(manifest,error),"reject unsupported major version");
    cygi::Json::Parse(R"({"format":"cycapture","version":1,"session_id":"test","sources":[{"id":"gpu","status":"measured","path":"../escape"}]})",manifest);
    test(!cyinsights::ValidateManifest(manifest,error),"reject traversal");
    cygi::Json::Parse(R"({"format":"cycapture","version":1,"session_id":"test","sources":[{"id":"gpu","status":"measured","path":"C:/escape"}]})",manifest);
    test(!cyinsights::ValidateManifest(manifest,error),"reject drive path");
    cygi::Json::Parse(R"({"format":"cycapture","version":1,"session_id":"test","sources":[{"id":"gpu","status":"measured","path":"con.txt"}]})",manifest);
    test(!cyinsights::ValidateManifest(manifest,error),"reject reserved Windows device name");
    double seconds=0;cyinsights::ClockAnchor a{uint64_t(1)<<60,2,1000000,.000001};
    test(cyinsights::MapClock(a.ticks+1,a,seconds)&&std::abs(seconds-2.000001)<1e-12,"preserve integer ticks above 2^53");
    test(cyinsights::MapClock(a.ticks-1,a,seconds)&&std::abs(seconds-1.999999)<1e-12,"map before clock anchor without unsigned wrap");
    a.frequency=0;test(!cyinsights::MapClock(0,a,seconds),"missing frequency is unavailable");
    a.frequency=1;a.uncertainty_seconds=-1;test(!cyinsights::MapClock(0,a,seconds),"invalid clock uncertainty");
    {
        auto nested=[](size_t depth,bool object){std::string text;for(size_t i=0;i<depth;++i)text+=object?"{\"a\":":"[";text+="1";for(size_t i=0;i<depth;++i)text+=object?"}":"]";return text;};
        cygi::Json parsed;std::string problem;
        test(cygi::Json::Parse(nested(256,false),parsed,&problem)&&cygi::Json::Parse(nested(256,true),parsed,&problem),"documents nested far beyond real captures are read");
        for(size_t depth:{size_t(257),size_t(2000),size_t(200000)})for(bool object:{false,true}) {
            problem.clear();test(!cygi::Json::Parse(nested(depth,object),parsed,&problem)&&problem.find("nesting")!=std::string::npos,"excessive nesting is refused instead of exhausting the stack");}
        test(cygi::Json::Parse("["+nested(200,false)+","+nested(200,true)+"]",parsed,&problem),"sibling containers do not accumulate depth");
        fs::create_directory(dir/"deep");std::ofstream(dir/"deep/manifest.json")<<nested(100000,true);
        test(!cyinsights::Pack(dir/"deep",dir/"deep.cycapture",error),"malformed manifest is an ordinary capture error");
    }
    {
        const auto root=dir/"caches";
        auto cache=cyinsights::CaptureCache::Create({},root);const auto path=cache->Path();fs::create_directories(path/"analysis");std::ofstream(path/"analysis/timing.cyindex")<<"index";
        test(cyinsights::CaptureCache::Create({},root)->Path()!=path,"each opened capture has its own cache");
        struct Reader {std::ifstream file;};
        auto reader=std::make_shared<Reader>();reader->file.open(path/"analysis/timing.cyindex");
        auto shared=cyinsights::KeepCache(std::move(reader),cache);auto worker=shared;
        cache.reset();shared.reset();test(fs::exists(path/"analysis/timing.cyindex"),"background work keeps the cache of a closed capture");
        worker.reset();test(!fs::exists(path),"the last reader closes its files, then removes the cache");
        test(!cyinsights::KeepCache(std::shared_ptr<Reader>(),cyinsights::CaptureCache::Create({},root)),"a missing reader stays missing");
        // A finished process stands for one that crashed.
        wchar_t command[]=L"cmd.exe /c exit";STARTUPINFOW startup{sizeof(startup)};PROCESS_INFORMATION process{};
        test(CreateProcessW(nullptr,command,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&process)!=0,"short-lived process starts");
        WaitForSingleObject(process.hProcess,10000);const auto dead=std::to_string(process.dwProcessId),live=std::to_string(GetCurrentProcessId());CloseHandle(process.hThread);
        const char* kept[]={"notes","12_34_56","comparison_12","12_","_34","report_12_34"};
        for(const auto& name:{dead+"_100","comparison_"+dead+"_100",live+"_100"})fs::create_directories(root/name/"analysis");
        for(const auto* name:kept)fs::create_directories(root/name);std::ofstream(root/(dead+"_200"))<<"file";
        CloseHandle(process.hProcess);
        test(cyinsights::CaptureCache::RemoveAbandoned(root)==2&&!fs::exists(root/(dead+"_100"))&&!fs::exists(root/("comparison_"+dead+"_100")),"caches of ended processes are removed");
        bool intact=fs::exists(root/(live+"_100"))&&fs::exists(root/(dead+"_200"));for(const auto* name:kept)intact&=fs::exists(root/name);
        test(intact,"running instances and unrelated names are untouched");
        std::atomic<bool> cancel{true};fs::create_directories(root/(dead+"_300"));
        test(cyinsights::CaptureCache::RemoveAbandoned(root,&cancel)==0&&fs::exists(root/(dead+"_300")),"closing the application interrupts the cleanup");
        test(cyinsights::CaptureCache::RemoveAbandoned(dir/"absent")==0,"a missing cache folder is not an error");
    }
    std::error_code ec;fs::remove_all(dir,ec);std::cout<<checks<<" checks, "<<failures<<" failures\n";return failures?1:0;
}
