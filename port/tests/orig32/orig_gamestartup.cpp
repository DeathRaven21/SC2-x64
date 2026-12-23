#include "script_state.h"
#include "bvser.h"
#include "statvalues.h"
#include "../gamestartup_fixture.h"

namespace gamestartup {
using bvser32::Word;
static U wrapper,liveReader,session[4],prepared,manager;
static bool userPending,queued;
static std::string map,save;
static void __cdecl Debug() { Debugger();userPending=true; }
static U __cdecl Current() {
    if (userPending) User();
    userPending=false;
    return wrapper;
}
static void __fastcall Command(const char* text) { Execute(text); }
static void __stdcall Invitation(U owner,std::uint64_t id) {
    Check(owner==0x162341);
    Invite(id);
}
static U __stdcall Start(const char* path,U perf) {
    map=std::string(path)+(perf?":true":":false");
    if (Fail()) Message("StartScenario Error",(std::string("Unable to launch ")+path+":\nfailure").c_str());
    return !Fail();
}
static U* __cdecl ReplayFile(U* out,const char* name) {
    Replay(name);
    *out=Fail()?0:P(&prepared);
    return out;
}
static U __thiscall Root(stats32::Text* out) {
    stats32::Init(*out,"savegames\\");
    return P(out);
}
static U __cdecl UseDLC() { return Enabled(); }
static U __stdcall Open(U reader,const char* path) {
    Check(!liveReader);
    liveReader=reader;
    save=path;
    Save(path);
    return reader;
}
static void __stdcall Close(U reader) { Check(liveReader==reader);liveReader=0; }
static U* __stdcall ReadSession(U reader,U* result) {
    Check(liveReader==reader);
    session[3]=Manager();
    result[0]=P(session);
    result[1]=0;
    return result;
}
static U __cdecl ReadManager() { Check(Manager());return P(&manager); }
static U* __stdcall Prepare(U reader,U* out,U owner,U data,U control) {
    Check(liveReader==reader && data==P(session) && !control);
    Check(owner==(Manager()?P(&manager):0));
    *out=Fail()?0:P(&prepared);
    return out;
}
static void Host(char* name,char* path,bool owned) {
    Check(!queued && save==path);
    Scenario(name,path,owned);
    Call(0xefe003,{},{P(name)});
    Call(0xefe003,{},{P(path)});
}
static void __stdcall Prepared(char* name,char* path) { Host(name,path,true); }
static void __stdcall Offline(char* name,char* path,U owner) {
    Check(owner==(Manager()?P(&manager):0));
    Host(name,path,false);
}
static void __cdecl Begin(U value) { Check(!queued && value==P(&prepared));queued=true; }
template<class T> void Bind(U address,T hook) { HookJump(address,reinterpret_cast<void*>(hook)); }

struct Original {
    script32::State vm;
    U L=vm.Get();
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(Script()));
        stats32::Init(*reinterpret_cast<stats32::Text*>(0x152b060),"SC2");
        for (U address:{0x108e870,0x108e890,0x108e8b0}) Call(address);
        Word(0x18f207c)=0x162341;
        Bind(0x4e8cc0,Debug);
        Bind(0xac1100,Current);
        Bind(0x420dc0,Command);
        Bind(0xb000f0,Invitation);
        Bind(0xc9a3e0,Start);
        Bind(0xa74540,ReplayFile);
        Bind(0xacbf30,Root);
        Bind(0xacbe10,UseDLC);
        Bind(0xa775a0,Open);
        Bind(0xa77760,Close);
        Bind(0xa77ce0,ReadSession);
        Bind(0xa779c0,ReadManager);
        Bind(0xa77d80,Prepare);
        Bind(0xc4b5d0,Prepared);
        Bind(0xc4b710,Offline);
        Bind(0xa82a20,Begin);
        Bind(0xa3af40,Splash);
        Bind(0x523860,Message);
    }
    ~Original() {
        for (U address:{0x10bead0,0x10beaa0,0x10bea70}) Call(address);
        stats32::Take(*reinterpret_cast<stats32::Text*>(0x152b060));
    }
    std::string Value(const char* key) {
        Call(0x46f8c0,{},{L,P(key)});
        auto* raw=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        Check(raw);
        std::string value=raw;
        Call(0x426690,{},{L,1});
        return value;
    }
    void Run(int argc,const char* const* argv) {
        map.clear();
        queued=false;
        Check(!vm.Run(Setup().c_str()));
        Word(0x16875a0)=U(argc);Word(0x16875a4)=P(argv);
        Call(0xc9a520);
        Check(!vm.Top() && !userPending && !liveReader);
        Check(!vm.Run("replay=FrontEndData.replay_filename or ''"));
        Trace(queued,Value("profile").c_str(),map.c_str(),Value("replay").c_str());
    }
};
} // namespace gamestartup

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues();
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return gamestartup::Run<gamestartup::Original>(argc,argv);
}
