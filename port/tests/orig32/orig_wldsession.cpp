#include "blueprint.h"
#include "client32.h"
#include "../wldsession_fixture.h"

namespace wldsession {
using bvser32::Word;
using clients::Byte;
static U loader,ui,sim,agents,controller,device,particles;
static U menu,game,world,prefs[15]{},map[16]{},terrain[2]{},source[9]{};
static bool exited;
static U __cdecl GetLoader() { return P(&loader); }
static void __thiscall Activate(void*) { Log('A'); }
static void __thiscall Request(void*,const char* name,U mods) {
    Check(Word(mods+20)==2);
    LoaderRequest(name);
}
static bool __thiscall LoadReady(void*) { return Ready(); }
static U* __thiscall Take(void*,U* output) {
    Loaded();
    output[0]=output[1]=output[2]=0;
    if (!Fail()) {
        output[0]=game;
        output[1]=0x100;
        output[2]=P(map);
    }
    return output;
}
static void __thiscall LoaderUpdate(void*) { Update(); }
static void __thiscall SetEvents(void*,U events) { Check(events==0x152ad98);Log('E'); }
static void __thiscall PollClients(void*) { Log('k'); }
static void __thiscall ReadyClients(void*) { Log('Y'); }
static bool __thiscall Everyone(void*) { return EveryoneReady(); }
static bool __thiscall CheckTimeouts(void*) { Log('!');return false; }
static void __thiscall DeleteClients(void*,U) {}
static void __thiscall StartUI(void* state) {
    Check(P(state)==menu || P(state)==game);
    Log(P(state)==menu?'G':'U');
    Word(0x18ca62c)=P(&ui);
}
static void __cdecl FrontEnd() { Log('m'); }
static void __thiscall ResetUI(void*,U state) { Check(!state);Log('c'); }
static bool __thiscall SkipUI(void*) { return Skip(); }
struct Name { U fields[7]; };
static void __thiscall Dialog(void*,Name value) {
    Check(!std::strcmp(clients::String(P(&value)),"scenario"));Log('D');
}
static void __thiscall Wait(void*) { Log('w'); }
static void __thiscall Dismiss(void*) { Log('b'); }
static void __thiscall Prefetch(void*) { Log('P'); }
static bool __thiscall TexturesReady(void*) { Log('t');return true; }
static void __thiscall Interface(void*,bool replay) { Log(replay?'R':'g'); }
static void __thiscall Start(void*) { Log('S'); }
static void __thiscall Destroy(void*) { Log('K');if (RemoveOnDestroy()) Word(0x18ca62c)=0; }
static void __thiscall DeleteUI(void*,U) { Log('r'); }
static void __thiscall Scenes(void*) { Log('N'); }
static void __thiscall After(void*) { Log('I'); }
static U __cdecl Shared() { return menu; }
static U __cdecl List() { return 0x100; }
static void __stdcall Attach(U list) { Check(list==0x100);Log('a'); }
static void __stdcall Detach(U list) { Check(list==0x100);Log('d'); }
static void __cdecl Sample() { Log('M'); }
static void __thiscall Prefs(void*) { Log('V'); }
static U __thiscall ExitRequest(void*,int code,bool immediate) {
    Check(code==7);
    if (immediate) Log('x');
    else exited=true;
    return 1;
}
static U __cdecl Device() { return P(&device); }
static void __thiscall BeginFrame(void*) { Log('<'); }
static void __thiscall EndFrame(void*) { Log('>'); }
static void __thiscall ClearParticles(void*) {}
static void __cdecl ClearRender() {}
static U* __cdecl ReplayWriter(U* out,U launch,const char* name) {
    Check(launch==Word(0x18f069c) && !std::strcmp(name,"<LOC Engine0030>LastGame"));
    Log('h');
    *out=RecordOK()?0x1100:0;
    return out;
}
static U __cdecl CreateWorld(U* script,U* rules,U* data) {
    U launch=Word(0x18f069c);
    Check(*script==game && *data==P(map));
    *script=*rules=*data=0;
    auto s=Word(0x18ca63c)=Call(0xefe00e,{},{0x578});
    world=s;
    std::memset(reinterpret_cast<void*>(s),0,0x578);
    Word(s+0x28)=game;
    Word(s+0x30)=0x100;
    Word(s+0x34)=P(map);
    Word(s+0x4ac)=P(source);
    Byte(s+0x4bc)=Byte(launch+0x25);
    Byte(s+0x4bd)=Byte(launch+0x24);
    Byte(s+0x4be)=Byte(launch+0x26);
    Word(s+0x58)=15;
    Call(0x405770,{0,s+0x40},{P("scenario"),8});
    return s;
}
static U __stdcall CopyMap(U dest,U src) { Check(src==0x200);return dest; }
static void __stdcall FreeMap(U) {}
static void __stdcall ReleaseWorld(U s) {
    Check(world==s);
    Call(0x5e5560,{s+0x38});
    Log('v');
    world=0;
}
static U __cdecl Driver(U manager,U stream,U* info,U local) {
    Check(manager==P(&agents) && local==0 && Word(*info+4)==0x100 && Word(*info+8));
    Check(Word(*info+0x9c)==0x300 && !std::strcmp(clients::String(*info+0x6c),"de"));
    Check(bool(stream)==bool(Byte(world+0x4bd)));
    Installed(stream,Word(world+0x38));
    return P(&sim);
}
static void __thiscall DeleteDriver(void*,U) { Check(!world && !Word(0x18ca630));Log('z'); }
static U __thiscall GetClients(void*) { return P(&agents); }
static void __thiscall Poll(void*) { Log('p'); }
static void __thiscall Release(void*) { Log('B'); }
static void __thiscall StopDriver(void*) { Shutdown(); }
static bool __thiscall HasFrame(void*) { return Pending(); }
static U* __thiscall Frame(void*,U* out) { *out=0x400;return out; }
static void __stdcall ApplyFrame(U player,U frame) { Check(player==world && frame==0x400);Receive(); }
static void __stdcall Tick(float elapsed) { Advance(elapsed); }
static U* __cdecl Views(U* out) { out[0]=out[1]=out[2]=out[3]=0;return out; }
static void __thiscall Cameras(void*,U* views) { Check(!views[1]); }
static void __thiscall Last(void*) {}

struct Original {
    script32::State user,loaded;
    Original() {
        menu=P(user.wrapper);game=P(loaded.wrapper);
        blueprint32::Run(user,script);
        blueprint32::Run(loaded,script);
        static U load[7]{},provider[14]{},driver[14]{},clients[29]{},controls[24]{},ops[64]{},fx[1]{};
        loader=P(load);ui=P(provider);sim=P(driver);agents=P(clients);controller=P(controls);
        device=P(ops);particles=P(fx);
        load[0]=U(Activate);load[2]=U(Request);load[3]=U(LoadReady);load[4]=U(Take);load[5]=U(LoaderUpdate);
        provider[0]=U(DeleteUI);provider[1]=U(Dialog);provider[4]=U(Wait);provider[6]=U(Dismiss);
        provider[7]=U(Prefetch);provider[8]=U(TexturesReady);provider[9]=U(Interface);
        provider[10]=U(Start);provider[11]=U(Destroy);provider[12]=U(Scenes);provider[13]=U(After);
        driver[0]=U(DeleteDriver);driver[2]=U(StopDriver);driver[3]=U(GetClients);
        driver[4]=U(Last);driver[5]=U(Poll);driver[7]=U(Release);driver[8]=U(HasFrame);
        driver[9]=U(Frame);driver[13]=U(Cameras);
        clients[0]=U(DeleteClients);clients[10]=U(SetEvents);clients[11]=U(ReadyClients);
        clients[12]=U(Everyone);clients[18]=U(PollClients);clients[28]=U(CheckTimeouts);
        controls[2]=U(ResetUI);controls[23]=U(SkipUI);
        ops[62]=U(BeginFrame);ops[63]=U(EndFrame);fx[0]=U(ClearParticles);
        Word(0x18ca5d0)=P(&controller);
        Word(0x18cd430)=particles;
        Word(0x18f1c90)=P(prefs);
        map[13]=P(terrain);map[15]=0x300;terrain[1]=0x200;
        source[7]=15;
        Call(0x405770,{0,P(source)+4},{P("local"),5});
        auto hook=[](U address,auto callback){ HookJump(address,reinterpret_cast<void*>(callback)); };
        hook(0xa7eca0,GetLoader);hook(0xa3b590,StartUI);hook(0xa3b400,FrontEnd);hook(0xac1100,Shared);
        hook(0xa68420,List);hook(0xa68480,Attach);hook(0xa684c0,Detach);hook(0xbbca20,Sample);
        hook(0xacaa50,Prefs);hook(0xaf0080,ExitRequest);hook(0x4332a0,Device);
        hook(0x9d3ea0,ClearRender);hook(0x9cf1c0,ClearRender);
        hook(0xa73b10,ReplayWriter);hook(0xa8d5f0,CreateWorld);hook(0x626e30,CopyMap);
        hook(0x627110,FreeMap);hook(0xa89240,ReleaseWorld);hook(0x86e220,Driver);
        hook(0xa89f20,ApplyFrame);hook(0xa8bcb0,Tick);hook(0x9c13c0,Views);
    }
    U Phase() { return Word(0x18ca630); }
    bool HasLaunch() { return Word(0x18f069c); }
    void Launch() {
        U object[5]{},launch=0;
        blueprint32::Get(menu,object,"setup");
        Call(0xa823f0,{},{P(&launch),P(object)});
        blueprint32::Release(object);
        Byte(launch+0x24)=Record();
        Byte(launch+0x25)=Replay();
        Byte(launch+0x26)=NoRestart();
        Call(0xa82a20,{},{launch});
    }
    void Step() {
        if (Phase()==1) {
            Begin();
            prefs[13]=Save();
            U p=Word(0x18f069c);
            U mgr=Word(p+0x28);
            Call(bvser32::Slot(mgr,0),{0,mgr},{1});
            Word(p+0x28)=P(&agents);
        }
        Check(Call(0xa82280,{},{0x3e000000})&255);
    }
    void Resume() { Call(0xa81330); }
    void ExitWhenPlaying() { Byte(0x18ca5e6)=1; }
    void Restart() { Call(0xa81390); }
    void Exit() { Word(0x18ca630)=13; }
    void Stop() { Call(0xa81fd0); }
    bool Failed() { return exited; }
    void Finish() {
        Check(!world && !Word(0x18f0698) && !Word(0x18ca62c) && !loaded.Top() && !user.Top());
        Check(!Byte(0x18ca5e6));
        Call(0xa75020,{0x18f069c});
        Word(0x18f069c)=0;
        exited=false;
    }
};
} // namespace wldsession

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    clients::Init();
    return wldsession::Run<wldsession::Original>(argc,argv);
}
