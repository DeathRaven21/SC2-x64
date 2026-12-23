#include "frontend_scene.h"
#include "blueprint.h"
#include "../gamemenu_fixture.h"

namespace gamemenu {
using frontend32::Word;
using frontend32::Byte;
constexpr U handlers[]{0xbe2180,0xbe22d0,0xbe2470,0xbe2d40,0xbe2ba0,0xbe2760,0xbe2a50,0xbe2e90};
constexpr U panel=0x18f3d10,layer=0x18f3aa8;
static frontend32::Scene scene,options;
static frontend32::Control items[5];
static U world[0x600/4]{},manager[2]{},ops[20]{},input[24]{},driver[2]{},slots[20]{},armies[1]{};
static U registered,confirm,cleanup,current;
static bool exited;
static Trial plan{};
static U __cdecl AtExit(U func) { cleanup=func;return 0; }
static U __stdcall Load(const char* alias,const char* name) {
    Check(!std::strcmp(alias,"ingame_menu") && !std::strcmp(alias,name));
    Mark('l');return scene.Address();
}
static void __stdcall Remove(const char* alias) {
    Check(!std::strcmp(alias,"ingame_menu"));
    Mark('r');
}
static void Register(const char* name,U f) {
    for (U i=0;i<8;++i) if (handlers[i]==f) {
        Check(!std::strcmp(name,actions[i]));
        registered|=1u<<i;
        return;
    }
    std::abort();
}
static void __fastcall Drop(U,const char* name) {
    for (U i=0;i<8;++i) if (!std::strcmp(name,actions[i])) {
        Check(registered&(1u<<i));
        registered&=~(1u<<i);
        return;
    }
    std::abort();
}
static void Focus(U item) {
    Check(item==layer || item==items[4].Address());
    Mark('F',item!=layer);
}
static void Refresh(U item) {
    for (U i=0;i<3;++i) if (item==items[i].Address()) { Mark('D',i);return; }
    std::abort();
}
static void __cdecl Hide(U s) { Check(s==scene.Address());Mark('V',0); }
static void __cdecl Show(U s) { Check(s==scene.Address());Mark('V',1); }
static void __stdcall Score(U n) { Check(!n);Mark('B'); }
static void __cdecl Pause() { Mark('P'); }
static void __cdecl Resume() { Mark('R'); }
static void __cdecl HideWorld() { Mark('G',0); }
static void __cdecl ShowWorld() { Mark('G',1); }
static U __thiscall Input(void*) { return P(input); }
static U __cdecl IsCurrent() { return current!=0; }
static U __cdecl Campaign() { return current==2; }
static void __stdcall Options(U yes) { Check(yes==1);Mark('O'); }
static void __stdcall Files(U yes) {
    Check(yes==1);
    Mark('S',Word(0x18f73b4)+2*Byte(0x18f7402));
}
static void __stdcall Request(const char* text,const char* yes,U cb,const char* no,U a,U b,U c,U d,U e,U flag) {
    Check((cb==0xbe2080 || cb==0xbe1fd0) && !(a|b|c|d|e) && flag==1);
    confirm=cb;
    Dialog(text,yes,no,cb==0xbe2080);
}
static U __stdcall ReadGame(U data) { Byte(data+0xd1)=plan.InhibitRestart();return 1; }
static void __thiscall Eject(void*) { Mark('E'); }
static void __thiscall Stop(void*,U) { Mark('A'); }
static void __thiscall Quit(void*,U) { Mark('Q'); }
static void __cdecl Summary() { Mark('Y'); }
static void __stdcall Exit(U reason,U now) { Check(reason==7 && !now);exited=true; }
template<class F> static void Hook(U address,F f) { HookJump(address,reinterpret_cast<void*>(f)); }
struct Original {
    script32::State vm;
    Original() {
        frontend32::Prepare();
        frontend32::focus=Focus;frontend32::refresh=Refresh;
        frontend32::registration=Register;frontend32::localize=Localize;
        Hook(0xefdfec,AtExit);
        Call(0x1090c30);
        Check(cleanup==0x10bfd20);
        Call(cleanup);
        Call(0x1066560);
        Call(0x1090c40);
        U f=Word(0x1528298);
        Check(f==0x18f3d18 && Word(f+20)==0xbe2ef0);
        std::printf("%s %s %s\n",reinterpret_cast<const char*>(Word(f+4)),
                    reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Hook(0xb26ad0,Load);Hook(0xb26c20,Remove);Hook(0xb27250,Drop);
        Hook(0xc08d10,Score);Hook(0xa89c80,Pause);Hook(0xa89d30,Resume);
        Hook(0xc28290,HideWorld);Hook(0xc283f0,ShowWorld);
        Hook(0xaea870,IsCurrent);Hook(0xad8390,Campaign);
        Hook(0xc5ed90,Options);Hook(0xc8c6b0,Files);Hook(0xc88080,Request);
        Hook(0xad82d0,ReadGame);Hook(0xca7580,Summary);Hook(0xaf0080,Exit);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(gamemenu::Show));
        Word(0x18f6d28)=options.Address();
        ops[14]=P(reinterpret_cast<void*>(Input));
        manager[0]=P(ops);Word(0x18ca5d0)=P(manager);
        slots[1]=P(reinterpret_cast<void*>(Eject));
        slots[18]=P(reinterpret_cast<void*>(Quit));slots[19]=P(reinterpret_cast<void*>(Stop));
        driver[0]=P(slots);
        for (U i=0;i<5;++i) items[i].Init(widgets[i]);
    }
    void Begin(Trial t) {
        plan=t;
        current=t.Manager();exited=false;confirm=0;
        Check(Call(0xbe1af0)==panel);
        options.Reset(t.Options(),true);
        scene.Reset(t.Ready(),t.Active());
        Byte(0x18ca540)=t.Pad();Byte(0x18f4a68)=t.Score();
        Word(0x18ca63c)=P(world);Word(0x18ca630)=t.Phase();
        Word(0x18f60b4)=current;Word(0x18f0698)=t.Driver()?P(driver):0;
        world[0x38/4]=t.CanRestart();world[0x408/4]=P(armies);
        world[0x4c0/4]=t.Army()?0:~0u;armies[0]=1;
        Byte(P(world)+0x4bc)=t.Replay();Byte(P(world)+0x4be)=t.Multi();
        Byte(P(world)+0x560)=t.Hidden();Byte(P(input)+0x5c)=1;
        std::string script=std::string("ScenarioInfo={name='")+scenarios[t.Scenario()]+"'}";
        Check(!vm.Run(script.c_str()));
        blueprint32::Get(P(vm.wrapper),world+0x460/4,"ScenarioInfo");
        for (U i=0;i<5;++i) {
            items[i].Flag(0x9d)=1;items[i].Flag(0x78)=1;
            items[i].data[0x98/4]=8;
            if (t.Controls(i)) scene.Add(items[i]);
        }
        Call(0xbe1b20);
        Check(Word(panel)==scene.Address() && registered==(t.Pad()?255u:254u));
        Check(items[4].data[0x98/4]==(t.Pad()&&t.Controls(4)?12u:8u));
        Call(0xbe1ae0,{items[4].Address()});
        Check(items[4].data[0x98/4]==12);
    }
    void Show(bool state) { Call(0xbe1d00,{},{U(state)}); }
    void Toggle() {
        if (!plan.Session()) Word(0x18ca63c)=0;
        Check(!vm.Run("assert(UIToggleMainMenu(28)==28)"));
        Word(0x18ca63c)=P(world);
        Check(Call(0xbe2f80)==1);
    }
    void Inspect() {
        U enabled=0;
        for (U i=0;i<3;++i) enabled|=U(items[i].Flag(0x9d))<<i;
        Result(scene.Visible(),Byte(panel+4),enabled,items[3].Flag(0x78),Byte(P(input)+0x5c),Word(0x18ca630),exited);
    }
    bool Press() {
        U index=plan.Action(),event[20]{};
        if (!(registered&(1u<<index))) return false;
        event[0]=plan.ControllerBack()?16:13;
        event[6]=plan.Key();event[14]=plan.ControllerBack()?3:2;
        return frontend32::Dispatch(handlers[index],items[0],event,plan.Extra()?"long action payload":"");
    }
    void Confirm() {
        if (!confirm) return;
        current=plan.ConfirmManager();Word(0x18f60b4)=current;
        Call(confirm);
    }
    void End() {
        Call(0xbe1c80);
        Check(!registered && !Word(panel) && !Byte(panel+5) && !vm.Top());
        Call(0xbe1b10);
        blueprint32::Release(world+0x460/4);
    }
};
} // namespace gamemenu

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    script32::Runtime runtime;
    bvser32::Redirect();
    return gamemenu::Run<gamemenu::Original>(argc,argv);
}
