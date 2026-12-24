// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "CaptureCache.hpp"
#include <Windows.h>
#include <algorithm>
#include <chrono>
#include <vector>
namespace fs=std::filesystem;
namespace cyinsights {
namespace {
constexpr const wchar_t* Prefixes[]={L"",L"comparison_"};
bool Digits(const std::wstring& text){return !text.empty()&&std::all_of(text.begin(),text.end(),[](wchar_t c){return c>=L'0'&&c<=L'9';});}
// Accepts only <prefix><pid>_<number>, the names NewName produces.
DWORD Owner(const std::wstring& name) {
    for(const std::wstring prefix:Prefixes) {
        if(name.compare(0,prefix.size(),prefix)!=0)continue;
        const auto rest=name.substr(prefix.size());const auto split=rest.find(L'_');
        if(split==std::wstring::npos||split>10||!Digits(rest.substr(0,split))||!Digits(rest.substr(split+1)))continue;
        const auto pid=std::stoull(rest.substr(0,split));
        if(pid&&pid<=MAXDWORD)return static_cast<DWORD>(pid);
    }
    return 0;
}
bool Running(DWORD pid,const fs::path& directory) {
    if(pid==GetCurrentProcessId())return true;
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
    if(!process)return GetLastError()!=ERROR_INVALID_PARAMETER;
    bool running=WaitForSingleObject(process,0)==WAIT_TIMEOUT;
    // Windows reuses process IDs: a process younger than the cache is not its owner.
    FILETIME created{},exited{},kernel{},user{};WIN32_FILE_ATTRIBUTE_DATA data{};
    if(running&&GetProcessTimes(process,&created,&exited,&kernel,&user)&&
       GetFileAttributesExW(directory.c_str(),GetFileExInfoStandard,&data)&&
       CompareFileTime(&created,&data.ftCreationTime)>0)running=false;
    CloseHandle(process);return running;
}
}
fs::path CaptureCache::Root() {
    std::vector<wchar_t> temp(32768);
    const auto length=GetTempPathW(static_cast<DWORD>(temp.size()),temp.data());
    if(!length||length>=temp.size())return fs::temp_directory_path()/"CyInsights";
    return fs::path(temp.data())/"CyInsights";
}
std::string CaptureCache::NewName(const std::string& prefix) {
    // Two documents opened within one clock tick still need distinct names.
    static std::atomic<long long> last{0};
    long long now=std::chrono::steady_clock::now().time_since_epoch().count(),previous=last.load();
    do {now=std::max(now,previous+1);}while(!last.compare_exchange_weak(previous,now));
    return prefix+std::to_string(GetCurrentProcessId())+"_"+std::to_string(now);
}
std::shared_ptr<CaptureCache> CaptureCache::Create(const std::string& prefix,const fs::path& root) {
    return std::shared_ptr<CaptureCache>(new CaptureCache(root/NewName(prefix)));
}
CaptureCache::~CaptureCache() {
    // A file still held elsewhere is not an error: the next start removes it.
    std::error_code error;fs::remove_all(path_,error);
}
unsigned CaptureCache::RemoveAbandoned(const fs::path& root,const std::atomic<bool>* cancel) {
    unsigned removed=0;std::error_code error;
    std::vector<fs::path> abandoned;
    for(fs::directory_iterator it(root,error),end;!error&&it!=end;it.increment(error)) {
        std::error_code ignored;
        if(!it->is_directory(ignored)||it->is_symlink(ignored))continue;
        const auto pid=Owner(it->path().filename().wstring());
        if(pid&&!Running(pid,it->path()))abandoned.push_back(it->path());
    }
    for(const auto& path:abandoned) {
        if(cancel&&cancel->load())break;
        std::error_code failed;fs::remove_all(path,failed);
        if(!failed)++removed;
    }
    return removed;
}
}
