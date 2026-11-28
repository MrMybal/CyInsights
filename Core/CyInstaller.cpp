// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "CyInstaller.hpp"
#include "AppPaths.hpp"
#include <Windows.h>
#include <fstream>
#include <thread>

namespace cyinsights::installer {
namespace {
cygi::Json Read(const fs::path& file) {
    if(fs::file_size(file)>1024*1024)throw std::runtime_error("CyInstaller metadata is too large");
    std::ifstream in(file,std::ios::binary);std::string text((std::istreambuf_iterator<char>(in)),{});
    cygi::Json data;if(!in||!cygi::Json::Parse(text,data)||!data.IsObject())throw std::runtime_error("Invalid CyInstaller metadata");
    return data;
}
std::wstring Command(const fs::path& exe,const std::vector<std::wstring>& args) {
    auto line=Quote(exe.wstring());for(const auto& arg:args)line+=L" "+Quote(arg);return line;
}
struct Handle {HANDLE h=nullptr;~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}operator HANDLE()const{return h;}};
}
std::wstring Quote(const std::wstring& arg) {
    if(!arg.empty()&&arg.find_first_of(L" \t\"")==std::wstring::npos)return arg;
    std::wstring out=L"\"";size_t slashes=0;
    for(auto c:arg){if(c==L'\\'){++slashes;continue;}out.append(c==L'"'?slashes*2+1:slashes,L'\\');slashes=0;out+=c;}
    out.append(slashes*2,L'\\');return out+L"\"";
}
Installation Inspect(const fs::path& root) {
    Installation out{root,false,"Use the official Setup or complete CyInstaller Portable ZIP to enable updates. Development and older portable copies do not check automatically."};
    try {
        auto engine=root/L"_cyinstall";if(!fs::exists(engine))return out;
        out.message="CyInstaller installation is incomplete. Use its Repair action or the official Setup; no legacy updater will be used.";
        if(!fs::is_regular_file(engine/L"cyinstall.exe")||!fs::is_regular_file(engine/L"cyinstall-ui.exe"))return out;
        auto install=Read(engine/L"app-install.json"),manifest=Read(engine/L"cyinstaller.json");
        if(install["app_id"].AsString()!=AppId||manifest["app"]["id"].AsString()!=AppId)return out;
        if(install["portable"].AsBool()) {
            auto marker=Read(engine/L"portable.json");
            if(marker["portable_format"].AsNumber()!=1||marker["app_id"].AsString()!=AppId||
               install["install_dir"].AsString()!=".")return out;
            ResolvePortableDataPath(root,fs::u8path(install["paths"]["config"].AsString()));
            out.portable=true;
        }else if(!fs::equivalent(fs::u8path(install["install_dir"].AsString()),root))return out;
        out.managed=true;out.message=out.portable?"Updates use this portable copy's local CyInstaller engine.":"Updates are managed by this installation's CyInstaller engine.";
    }catch(const std::exception& e){out.message+=std::string(" ")+e.what();}
    return out;
}
Result ParseResult(int exit_code,const std::string& text) {
    Result result;result.code=exit_code;size_t start=0;bool found=false;std::string last_error;
    while(start<text.size()) {
        auto end=text.find('\n',start);if(end==std::string::npos)end=text.size();
        cygi::Json event;if(cygi::Json::Parse(text.substr(start,end-start),event)) {
            if(event["type"].AsString()=="result"){result.data=event;found=true;}
            if(event["type"].AsString()=="log"&&event["level"].AsString()=="error")last_error=event["message"].AsString();
        }start=end+1;
    }
    if(!found||result.data["code"].GetType()!=cygi::Json::Type::number||result.data["code"].AsNumber()!=double(exit_code)) {
        result.code=-1;result.message="CyInstaller returned no matching final result (process code "+std::to_string(exit_code)+").";return result;
    }
    result.message=result.data["message"].AsString();if(result.message.empty())result.message=last_error;
    if(result.message.empty())result.message=result.data["status"].AsString();
    return result;
}
Result Run(const Installation& install,const std::vector<std::wstring>& args,const std::atomic_bool& cancel,std::chrono::milliseconds timeout) {
    if(!install.managed)return {-1,{},install.message};
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};Handle read,write;
    if(!CreatePipe(&read.h,&write.h,&sa,0)||!SetHandleInformation(read,HANDLE_FLAG_INHERIT,0))return {-1,{},"Cannot create CyInstaller output pipe"};
    // Restrict handle inheritance to this pipe, never capture/SDK sockets or file handles.
    SIZE_T bytes=0;InitializeProcThreadAttributeList(nullptr,1,0,&bytes);std::vector<char> attributes(bytes);
    auto list=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributes.data());
    if(!InitializeProcThreadAttributeList(list,1,0,&bytes))return {-1,{},"Cannot prepare CyInstaller process"};
    const bool inherited=UpdateProcThreadAttribute(list,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,&write.h,sizeof(HANDLE),nullptr,nullptr)!=FALSE;
    STARTUPINFOEXW si{};si.StartupInfo.cb=sizeof(si);si.StartupInfo.dwFlags=STARTF_USESTDHANDLES;
    si.StartupInfo.hStdOutput=si.StartupInfo.hStdError=write;si.lpAttributeList=list;
    auto exe=install.root/L"_cyinstall/cyinstall.exe";std::vector<std::wstring> all{L"--json"};all.insert(all.end(),args.begin(),args.end());auto line=Command(exe,all);
    PROCESS_INFORMATION pi{};const bool launched=inherited&&CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|EXTENDED_STARTUPINFO_PRESENT,nullptr,install.root.c_str(),&si.StartupInfo,&pi);
    DeleteProcThreadAttributeList(list);if(!launched)return {-1,{},"Cannot start the installed CyInstaller engine (Windows error "+std::to_string(GetLastError())+")"};
    Handle process{pi.hProcess},thread{pi.hThread};CloseHandle(write.h);write.h=nullptr;
    auto began=std::chrono::steady_clock::now();std::string output;char buffer[8192];bool aborted=false;
    for(;;) {
        if(cancel||std::chrono::steady_clock::now()-began>timeout){aborted=true;break;}
        DWORD available=0;if(PeekNamedPipe(read,nullptr,0,nullptr,&available,nullptr)&&available) {
            DWORD received=0;if(ReadFile(read,buffer,std::min<DWORD>(available,sizeof(buffer)),&received,nullptr))output.append(buffer,received);
            if(output.size()>4*1024*1024){aborted=true;break;}continue;
        }
        if(WaitForSingleObject(process,0)==WAIT_OBJECT_0){
            if(PeekNamedPipe(read,nullptr,0,nullptr,&available,nullptr)&&available)continue;
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    if(aborted){TerminateProcess(process,6);WaitForSingleObject(process,5000);return {-1,{},cancel?"CyInstaller operation cancelled":"CyInstaller timed out or exceeded its output limit"};}
    DWORD code=1;GetExitCodeProcess(process,&code);return ParseResult(static_cast<int>(code),output);
}
Window::~Window(){if(process_)CloseHandle(process_);}
bool Window::Running(){if(!process_)return false;if(WaitForSingleObject(process_,0)==WAIT_TIMEOUT)return true;CloseHandle(process_);process_=nullptr;return false;}
bool Window::Open(const Installation& install,bool rollback,const fs::path& session,std::string& error) {
    if(!install.managed||Running()){error="CyInstaller is unavailable or already open.";return false;}
    auto exe=install.root/L"_cyinstall/cyinstall-ui.exe";
    std::vector<std::wstring> args=rollback?std::vector<std::wstring>{L"startup"}:std::vector<std::wstring>{L"update",L"ui"};
    args.insert(args.end(),{L"--wait-pid",std::to_wstring(GetCurrentProcessId()),L"--relaunch"});
    if(!session.empty()){args.push_back(L"--relaunch-args");args.push_back(L"--cy-session "+Quote(session.wstring()));}
    auto line=Command(exe,args);STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
    DWORD flags=CREATE_NEW_PROCESS_GROUP|CREATE_BREAKAWAY_FROM_JOB;
    if(!CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,FALSE,flags,nullptr,install.root.c_str(),&si,&pi)&&
       !CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,FALSE,flags&~CREATE_BREAKAWAY_FROM_JOB,nullptr,install.root.c_str(),&si,&pi)) {
        error="Cannot open the installed CyInstaller window (Windows error "+std::to_string(GetLastError())+")";return false;
    }CloseHandle(pi.hThread);process_=pi.hProcess;return true;
}
void SaveSession(const fs::path& file,const std::vector<fs::path>& paths) {
    auto data=cygi::Json::Object();data["app_id"]=AppId;data["paths"]=cygi::Json::Array();
    for(const auto& path:paths)if(path.is_absolute())data["paths"].Push(path.u8string());
    fs::create_directories(file.parent_path());auto temp=file;temp+=L".tmp";
    {std::ofstream out(temp,std::ios::binary);out<<data.Write(2);out.flush();if(!out)throw std::runtime_error("Cannot preserve open captures before updating");}
    if(!MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Cannot commit the update session");
}
std::vector<fs::path> ReadSession(const fs::path& file) {
    std::vector<fs::path> out;auto data=Read(file);if(data["app_id"].AsString()!=AppId)throw std::runtime_error("Invalid update session identity");
    if(data["paths"].Size()>256)throw std::runtime_error("Update session has too many captures");
    for(const auto& value:data["paths"].Items()){auto path=fs::u8path(value.AsString());if(path.is_absolute()&&fs::is_regular_file(path))out.push_back(path);}
    return out;
}
}
