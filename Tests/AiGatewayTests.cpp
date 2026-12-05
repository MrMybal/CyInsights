// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#include "AiGateway.hpp"
#include "AiInsight.hpp"
#include <atomic>
#include <fstream>
#include <future>
#include <iostream>
using namespace cyinsights;
using J=cymcp::Json;
void Check(bool v,const char* text){if(!v)throw std::runtime_error(text);}
template<class F> void Fails(const char* code,F f){try{f();}catch(const cymcp::Error& e){if(e.code!=code)throw std::runtime_error(std::string("Expected ")+code+", got "+e.code+": "+e.what());return;}throw std::runtime_error("Expected rejection");}
int main(int argc,char** argv){try{
    auto root=std::filesystem::temp_directory_path()/("CyAiGateway-"+cymcp::random_token(16));
    std::filesystem::create_directories(root/"DocData");
    struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove_all(p,e);}}cleanup{root};
    std::ofstream(root/"DocAI.md")<<"PRIVATE_DOCUMENT: use measured timings\n";
    std::ofstream(root/"DocData"/"data.js")<<"window.CYDOC_DATA={pages:[]};\n";
    std::ofstream(root/"DocData"/"manifest.json")<<"{\"pages\":[]}";
    auto catalog=J::parse(std::ifstream(argc>1?std::filesystem::path(argv[1]):std::filesystem::path(CYINSIGHTS_SOURCE_DIR)/"AI/app/operations.json"));
    auto registry=std::make_shared<cymcp::Registry>(cymcp::Policy::allow_all());
    std::atomic_int calls=0;
    for(const auto& d:catalog.at("operations")) {
        auto schema=d.at("inputSchema");
        std::function<void(J&)> clean=[&](J& s){if(s.is_object())for(auto i=s.begin();i!=s.end();){if(i.key()=="pattern"||i.key().starts_with("x-")||i.key()=="$schema")i=s.erase(i);else{clean(i.value());++i;}}else if(s.is_array())for(auto& x:s)clean(x);};clean(schema);
        auto name=d.at("id").get<std::string>();
        registry->add({name,d.at("description"),schema,{{"type","object"}},true,
            [&,name](const J&,const cymcp::CallContext& c){c.cancellation.check();if(name=="filter_function")throw cymcp::Error("AccessDenied","Controlled operation");++calls;return J{{"name",name},{"principal",c.principal}};}});
    }
    registry->add({"analysis.logs","Retained diagnostics",{{"type","object"}},J::object(),true,
        [&](const J&,const cymcp::CallContext& c){c.cancellation.check();++calls;return J("before\nERROR one\nafter\nerror two\nend\nerror three\n");}});
    cymcp::CallContext alice,bob;alice.principal="PRIVATE_PRINCIPAL";bob.principal="bob";
#if CYMCP_INSIGHT_ENABLED
    cyi::Session session;cyi::Config trace;trace.file=cymcp::path_utf8(root/"capture.cytrace");std::string error;Check(session.Start(trace,error),"Start shared session");
#endif
    auto resources=std::make_shared<cymcp::ResourceRegistry>(cymcp::Policy::allow_all());
    std::atomic_int reads=0;cymcp::Resource lazy;lazy.uri="cyinsights://lazy-guide";lazy.name="Lazy guide";lazy.size=4;
    lazy.read=[&](size_t a,size_t n,const auto&){++reads;return std::string("lazy").substr(a,n);};resources->add(lazy);
    auto lazyOptions=AiGatewayOptions({{"enabled",true},{"exposeResources",false},{"entries",J::array({{{"id","lazy"},{"title","Lazy guide"},{"uri",lazy.uri},{"kind","ai"}}})}},root,resources);
    auto lazyTools=MakeAiGateway(registry,lazyOptions,resources,false);
    lazyTools->invoke("cy_tools_search",{{"view","documentation"}},alice);Check(reads==0,"Discovery never loads documents");
    lazyTools->invoke("cy_resources_read",{{"uri",lazy.uri}},alice);Check(reads>0,"Explicit read loads document");
    auto options=AiGatewayOptions({{"enabled",true}},root,resources);options.page_size=2;
    for(bool code:{false,true}) {
#if !CYMCP_HAS_CODE_MODE
        if(code){Fails("Unsupported",[&]{MakeAiGateway(registry,options,resources,true);});continue;}
#endif
        auto tools=MakeAiGateway(registry,options,resources,code);
        Check(tools->size()==(code?6:5),"Only bootstrap tools loaded");
        Check(tools->describe().dump().find("PRIVATE_DOCUMENT")==std::string::npos,"No document body in bootstrap");
        auto groups=tools->invoke("cy_tools_search",{{"view","categories"}},alice);
        Check(groups.at("total_functions")==registry->size(),"Category counts cover every operation");
        size_t count=0;for(;;){for(auto& g:groups.at("categories"))count+=g.at("functions").get<size_t>();if(!groups.contains("nextCursor"))break;groups=tools->invoke("cy_tools_search",{{"view","categories"},{"cursor",groups.at("nextCursor")}},alice);}Check(count==registry->size(),"Paged category totals");
        auto selected=tools->invoke("cy_tools_search",{{"category","timing"},{"query","hotspot"}},alice);Check(selected.dump().find("timing.hotspots")!=std::string::npos,"Category and description search");
        Check(tools->invoke("cy_tools_describe",{{"name","view.filter_function"}},alice).dump().find("function")!=std::string::npos,"Schema loaded on demand");
        Fails("AccessDenied",[&]{tools->invoke("cy_tools_call",{{"name","view.filter_function"},{"arguments",{{"function","PRIVATE_ARGUMENT"}}}},alice);});
        Fails("InvalidParameters",[&]{tools->invoke("cy_tools_call",{{"name","view.filter_function"},{"arguments",{{"function",12}}}},alice);});
        auto simple=tools->invoke("cy_tools_call",{{"name","app.get_state"},{"arguments",J::object()}},alice);Check(simple.at("principal")==alice.principal,"Single API preserves identity");
        auto second=tools->invoke("cy_tools_call",{{"name","app.get_metadata"},{"arguments",J::object()}},alice);Check(second.at("name")=="get_metadata","Sequential API chain also works without Code Mode");
        const auto before=calls.load();J grep={{"text","error"},{"ignore_case",true},{"limit",1},{"context_lines",1}};
        auto page=tools->invoke("cy_tools_call",{{"name","analysis.logs"},{"arguments",J::object()},{"grep",grep}},alice);
        Check(page.at("matches").size()==1&&!page.at("matches")[0].at("before").empty(),"Native grep supplies context");
        auto uri=page.at("resource").at("uri");size_t matches=page.at("matches").size();
        Fails("ResourceNotFound",[&]{tools->invoke("cy_resources_read",{{"uri",uri}},bob);});
        while(!page.at("complete").get<bool>()){auto args=grep;args["uri"]=uri;args["cursor"]=page.at("nextCursor");page=tools->invoke("cy_resources_grep",args,alice);matches+=page.at("matches").size();}
        Check(matches==3&&calls==before+1,"Pagination never reexecutes command");
        Fails("InvalidParameters",[&]{auto invalid=grep;invalid["limit"]=0;tools->invoke("cy_tools_call",{{"name","analysis.logs"},{"arguments",J::object()},{"grep",invalid}},alice);});Check(calls==before+1,"Invalid grep rejected before invocation");
        auto docs=tools->invoke("cy_tools_search",{{"view","documentation"},{"kind","ai"}},alice);Check(docs.at("documentation")[0].at("readable"),"Registered guide readable");
        Check(tools->invoke("cy_resources_read",{{"uri","cyinsights://documentation/ai"}},alice).dump().find("PRIVATE_DOCUMENT")!=std::string::npos,"Guide read only on demand");
        auto noDocs=MakeAiGateway(registry,{},resources,false);Fails("InvalidParameters",[&]{noDocs->invoke("cy_tools_search",{{"view","documentation"}},alice);});
        auto custom=AiGatewayOptions({{"enabled",true},{"exposeResources",false},{"entries",J::array({{{"id","pdf"},{"title","Manual"},{"uri","https://example.invalid/manual.pdf"},{"format","pdf"}}})}},root,resources);
        auto links=MakeAiGateway(registry,custom,resources,code)->invoke("cy_tools_search",{{"view","documentation"}},alice);Check(!links.at("documentation")[0].at("readable"),"Custom format remains a link without fetching");
        if(code) {
            auto result=tools->invoke("cy_tools_execute",{{"code","const a=await tools.call('app.get_state',{});const b=await tools.call('app.get_metadata',{});return {first:a.name,second:b.name}; // PRIVATE_SCRIPT"}},alice);
            Check(result.at("calls")==2&&result.at("result").size()==2,"Multi API chain returns only selected fields");
            Fails("CodeModeScriptError",[&]{tools->invoke("cy_tools_execute",{{"code","return await tools.call('view.filter_function',{function:'x'});"}},alice);});
            auto cancel=alice;cancel.cancellation=alice.cancellation.child();cancel.cancellation.cancel();Fails("Cancelled",[&]{tools->invoke("cy_tools_execute",{{"code","return 1;"}},cancel);});
            std::vector<std::future<J>> concurrent;for(int i=0;i<4;++i)concurrent.push_back(std::async(std::launch::async,[tools,alice]{return tools->invoke("cy_tools_execute",{{"code","return (await tools.call('app.get_state',{})).name;"}},alice);}));
            for(auto& f:concurrent)Check(f.get().at("result")=="get_state","Independent concurrent VMs");
        }
    }
#if CYMCP_INSIGHT_ENABLED
    session.Stop();std::ifstream capture(root/"capture.cytrace",std::ios::binary);std::string bytes((std::istreambuf_iterator<char>(capture)),{});
    for(auto marker:{"PRIVATE_PRINCIPAL","PRIVATE_ARGUMENT","PRIVATE_SCRIPT","PRIVATE_DOCUMENT","https://example.invalid/manual.pdf"})Check(bytes.find(marker)==std::string::npos,"Capture excludes private payloads");
#endif
    std::cout<<"Gateway discovery, categories, grep, documentation, policies and execution passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
