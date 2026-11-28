// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "UpdateView.hpp"
#include "ManualView.hpp"
#include "../Core/CyInstaller.hpp"
#include "../Core/AppPaths.hpp"
#include <shellapi.h>
#include <cyui/Core.h>
#include <imgui.h>
#include <fstream>
#include <future>

namespace cyinsights {
namespace {
using namespace installer;
enum class Job {startup,confirm,check,automatic,configure};
struct Controller {
    Installation install=Inspect(ExecutableDirectory());
    bool visible=false,suppress=false,startup_done=false,confirmed=false,confirm_queued=false,checked=false,exit=false,automatic=true;
    std::string status=install.message,channel="stable";
    fs::path session;Window window;
    std::future<Result> task;Job job=Job::startup;
    std::atomic_bool cancel=false;
    ~Controller(){
        // Once a healthy frame has queued confirmation, let it reach the engine
        // even when the user closes the application immediately afterwards.
        if(job!=Job::confirm)cancel=true;
        if(task.valid())task.wait();
    }
    bool Busy(){return task.valid()||window.Running();}
    void Begin(Job kind,std::vector<std::wstring> args) {
        if(Busy()||!install.managed)return;
        job=kind;status="CyInstaller is working...";
        task=std::async(std::launch::async,[this,args=std::move(args)]{return Run(install,args,cancel);});
    }
    void Start(const fs::path& previous_session) {
        if(startup_done||task.valid())return;
        session=previous_session;
        if(!install.managed){startup_done=true;return;}
        task=std::async(std::launch::async,[this]{
            auto info=Run(install,{L"info"},cancel);
            if(!info.Success())return info;
            auto result=Run(install,{L"startup"},cancel);
            if(!result.Success())return result;
            // Migrate an explicit old choice only before the engine has saved
            // preferences. Never overwrite an existing CyInstaller user choice.
            try {
                auto preferences=UserDataDirectory()/L"updates.json";
                wchar_t local[32768]{};GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);
                auto settings=fs::path(local)/L"CyInstaller/apps"/AppId/L"settings.json";
                if(install.portable)settings=install.root/L"_cyinstall/state/settings.json";
                if(fs::is_regular_file(preferences)&&fs::file_size(preferences)<16384&&!fs::exists(settings)) {
                    std::ifstream in(preferences);std::string text((std::istreambuf_iterator<char>(in)),{});cygi::Json old;
                    if(cygi::Json::Parse(text,old)&&old.Has("automatic")){
                        auto migrated=Run(install,{L"config",L"set",L"auto_check",old["automatic"].AsBool(true)?L"true":L"false"},cancel);
                        if(!migrated.Success())return migrated;
                    }
                }
            }catch(const std::exception& e){return Result{-1,{},e.what()};}
            auto automatic_result=Run(install,{L"config",L"get",L"auto_check"},cancel);
            if(!automatic_result.Success())return automatic_result;
            auto channel_result=Run(install,{L"config",L"get",L"channel"},cancel);
            if(!channel_result.Success())return channel_result;
            result.data["auto_check"]=automatic_result.data["value"];
            result.data["channel"]=channel_result.data["value"];
            return result;
        });
    }
    void Poll() {
        if(!task.valid()||task.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
        Result result;try{result=task.get();}catch(const std::exception& e){result.message=e.what();}
        if((result.Available()&&job!=Job::check&&job!=Job::automatic)||(result.code==103&&job!=Job::startup)){
            result.message="Unexpected CyInstaller result code "+std::to_string(result.code)+": "+result.message;result.code=-1;
        }
        status=result.message;
        if(job==Job::startup) {
            startup_done=true;
            if(result.code==103) {
                exit=true;
                if(!window.Open(install,true,session,status))MessageBoxW(nullptr,
                    L"CyInstaller recommends rollback, but its window could not be opened. Repair this installation with the official Setup. This launch will stop.",
                    L"CyInsights - startup recovery",MB_OK|MB_ICONERROR);
            }else if(!result.Success()){install.managed=false;visible=true;}
            else {automatic=result.data["auto_check"].AsBool(true);channel=result.data["channel"].AsString();status="CyInstaller is ready.";}
        }else if(job==Job::confirm) {
            confirmed=result.Success();if(!confirmed)visible=true;
        }else if(job==Job::configure) {
            if(result.Success()) {if(result.data["key"].AsString()=="auto_check")automatic=result.data["value"].AsBool();else channel=result.data["value"].AsString();}
        }else if(job==Job::check||job==Job::automatic) {
            if(result.Available()){status="CyInstaller found version "+result.data["latest_version"].AsString()+". Open its update window for release notes and installation.";cyui::notify("A CyInsights update is available in Help > Updates",cyui::Tone::info);}
            else if(result.Success())status=result.data["offline"].AsBool()?"Offline: CyInstaller is displaying its cached check. Retry when connected.":result.message;
        }
        if(!result.Success()&&!result.Available()&&result.code!=103)status="CyInstaller ("+std::to_string(result.code)+"): "+result.message;
    }
    void Tick(bool ready) {
        Poll();
        if(!startup_done||!install.managed||exit||Busy())return;
        if(!confirm_queued&&ready){confirm_queued=true;Begin(Job::confirm,{L"confirm"});return;}
        if(confirmed&&!checked){checked=true;if(!suppress&&automatic)Begin(Job::automatic,{L"check",L"--auto"});}
    }
};
Controller& State(){static Controller controller;return controller;}
}
void BeginUpdateStartup(const fs::path& session){State().Start(session);}
bool UpdateStartupReady(){State().Poll();return State().startup_done;}
bool PrepareUpdateClose(const std::vector<fs::path>& paths){
    auto& s=State();if(!s.window.Running())return true;
    try {if(!s.session.empty())SaveSession(s.session,paths);return true;}
    catch(const std::exception& e){s.status=e.what();s.visible=true;return false;}
}
void UpdateMenu(){if(ImGui::BeginMenu("Help")){if(ImGui::MenuItem("User manual...","F1"))ShowManual("welcome");if(ImGui::BeginMenu("Documentation")){if(ImGui::MenuItem("Timeline and measurements"))ShowManual("timeline");if(ImGui::MenuItem("Quest GPU capture"))ShowManual("quest-capture");if(ImGui::MenuItem("Quest HUD and counters"))ShowManual("quest-hud");if(ImGui::MenuItem("AI / MCP / SDK"))ShowManual("ai");if(ImGui::MenuItem("Troubleshooting"))ShowManual("troubleshooting");ImGui::EndMenu();}if(ImGui::MenuItem("Updates..."))State().visible=true;ImGui::EndMenu();}}
void ShowUpdates(){State().visible=true;}
void SuppressAutomaticUpdateCheck(){State().suppress=true;}
bool UpdatesVisible(){return State().visible;}
bool UpdateExitRequested(){return State().exit;}
void DrawUpdates(bool can_install,const std::vector<fs::path>& reopen){
    auto& s=State();s.Tick(can_install);if(!s.visible)return;
    ImGui::SetNextWindowSize(cyui::dp(650,440),ImGuiCond_FirstUseEver);
    if(ImGui::Begin("Updates###CyInsightsUpdates",&s.visible,ImGuiWindowFlags_NoDocking)) {
        cyui::heading("CyInsights updates",1);cyui::badge("CYINSTALLER",cyui::Tone::accent);
        cyui::textDim("Application: %s",CYINSIGHTS_UPDATE_VERSION);
        cyui::beginCard("##update_status","Installation and updates");ImGui::TextWrapped("%s",s.status.c_str());
        if(s.install.managed){
            ImGui::BeginDisabled(s.Busy());
            bool automatic=s.automatic;if(cyui::toggleSwitch("Check automatically (CyInstaller schedule)",&automatic))s.Begin(Job::configure,{L"config",L"set",L"auto_check",automatic?L"true":L"false"});
            int channel=s.channel=="beta"?1:0;const char* channels[]{"Stable","Beta (includes test releases)"};
            if(ImGui::Combo("Release channel",&channel,channels,2))s.Begin(Job::configure,{L"config",L"set",L"channel",channel?L"beta":L"stable"});
            if(cyui::button("Check for updates"))s.Begin(Job::check,{L"check"});
            ImGui::EndDisabled();
            if(s.Busy())cyui::textDim("A CyInstaller operation or window is already open.");
            if(!can_install)cyui::callout(cyui::Tone::warning,"Stop captures and wait for analysis before installing. An active capture or analysis prevents the update from closing CyInsights.");
            ImGui::BeginDisabled(s.Busy()||!can_install);
            if(cyui::primaryButton("Open CyInstaller update window")){
                try{
                    s.session=UserDataDirectory()/L"Updates"/(L"reopen-"+std::to_wstring(GetCurrentProcessId())+L".json");
                    SaveSession(s.session,reopen);
                    if(s.window.Open(s.install,false,s.session,s.status))s.status="CyInstaller is open. Choose Later to keep working, or Update to save the session, close and restart.";
                }catch(const std::exception& e){s.status=e.what();}
            }ImGui::EndDisabled();
        }else {
            ImGui::TextWrapped("This copy has no valid local CyInstaller engine. Install the official offline Setup into a new empty folder, or extract the complete Portable ZIP. Existing installed settings are reused. Back up Data/ before migrating an older portable copy.");
            if(cyui::primaryButton("Open official downloads"))ShellExecuteW(nullptr,L"open",L"https://github.com/MrMybal/CyInsights/releases",nullptr,nullptr,SW_SHOWNORMAL);
        }
        cyui::endCard();
        ImGui::TextWrapped("CyInstaller owns release selection, HTTPS downloads, SHA-256 verification, installation and rollback. This release uses GitHub mode without a publisher signature. Stable is the default; test releases require Beta. Opening its window does not close CyInsights. Your traces stay in their current locations.");
    }ImGui::End();
}
}
