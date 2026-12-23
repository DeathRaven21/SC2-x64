#pragma once
#include "script_state.h"
#include "frontend_scene.h"
#include "ui_list_box.h"
#include "../hudtooltip_fixture.h"

namespace hudtooltip {
using frontend32::Word;
using frontend32::Byte;
using frontend32::Control;
namespace {
U world[0x568/4]{},wrapper,handler;
frontend32::Scene scene;
bool dropped;
U __cdecl Lua() { return wrapper; }
void __cdecl ShowUI(U where) { Check(where==scene.Address());events+='S'; }
void __cdecl HideUI(U where) { Check(where==scene.Address());events+='H'; }
U __stdcall Load(const char* alias,const char* path) {
    Open(alias,path);
    return scene.Address();
}
void __stdcall Unload(const char* alias) { Remove(alias); }
void Bind(const char* name,U call) {
    Check(!std::strcmp(name,"CloseRequest") && call==0xc19d70);
    handler=call;
}
void __fastcall Unbind(U,const char* name) {
    Check(!std::strcmp(name,"CloseRequest"));
    dropped=true;
}
Layout Read(U address) {
    Layout r{};
    std::memcpy(r.data(),reinterpret_cast<const void*>(address),28);
    return r;
}
void Set(U address,const std::string& value,U color=0) {
    stats32::Text text{};
    stats32::Init(text,value.c_str());
    U args[7]{};
    std::memcpy(args,&text,28);
    Call(address,{},{args[0],args[1],args[2],args[3],args[4],args[5],args[6],color});
}
} // namespace

struct Original {
    Trial t;
    Control items[Count],anchor;
    U definitions[Count][37]{},font[16]{},child[2]{};
    explicit Original(Trial t):t(t) {
        Byte(0x18ca540)=t.Pad();
        Byte(0x18f2508)=t.Space();
        Word(0x18ca63c)=P(world);
        Word(0x18ca770)=P(reinterpret_cast<void*>(ShowUI));
        Word(0x18ca66c)=P(reinterpret_cast<void*>(HideUI));
        std::memset(reinterpret_cast<void*>(0x18f4f78),0,0xe8);
        Check(Call(0xc18f00)==0x18f4f78);
        Check(!Byte(0x18f505c) && !Byte(0x18f505d));
        for (U p=0x18f4fb4;p<0x18f505c;p+=4) Check(!Word(p));
        Call(0xc18ef0,{0,0,0,0,0,0,Bits(.75f)});
        scene.Reset(t.Visible(),t.Active());
        font[1]=1;
        for (U i=0;i<Count;++i) {
            auto& e=items[i];
            if (i>=Text && i<=Time) {
                definitions[i][35]=i==Text && t.Wrap()?7:0;
                U p=e.Address();
                Check(Call(0xb1aba0,{0,scene.Address(),0,0,0,P(definitions[i])},{p,0})==p);
                ++font[1];
                Word(p+0xe4)=P(font);
            }
            e.Init(names[i]);
            e.Flag(0x78)=1;
            e.Flag(0x79)=0;
            std::memcpy(e.data+2,t.Rect(i).data(),28);
            scene.Add(e);
        }
        std::memcpy(anchor.data+2,t.Rect(Count).data(),28);
        child[0]=items[Text].Address();
        child[1]=items[Button].Address();
        for (U n=0;n<2;++n) {
            auto& group=items[n?Close:Simple];
            group.data[10]=P(child+n);
            group.data[11]=P(child+n+1);
        }
    }
    ~Original() {
        for (U i=Text;i<=Time;++i) {
            auto& item=items[i];
            Call(Word(item.data[0]),{0,item.Address()},{0});
            item.Name().capacity=15;
            item.Name().size=0;
        }
        Check(font[1]==1);
    }
    void OpenTip() {
        handler=0;dropped=false;
        Call(0xc19040);
        Check(bool(handler)==!t.Pad());
        Check(Word(0x18f4f78)==(t.Pad()?0:scene.Address()));
        if (t.Pad()) return;
        for (U k=0;k<4;++k) Check(Read(0x18f4fd0+28*k)==t.Rect(k));
        Check(Read(0x18f5040)==t.Rect(Button));
        Check(Word(0x18f4fac)==items[Close].Address() && Word(0x18f4fb0)==items[Button].Address());
    }
    void StateOf() {
        U mask=0;
        for (U k=0;k<Count;++k) mask|=U(items[k].Flag(0x78))<<k;
        State(scene.Visible(),Byte(0x18f505c),Byte(0x18f505d),
              !t.Pad() && (Call(0xc19d50)&255),mask,Word(0x18f4f7c),Word(0x18f4f80));
    }
    void Show(bool state,bool hidden) {
        Byte(P(world)+0x560)=hidden;
        Call(0xc19260,{0,U(state)});
    }
    void Update(float amount) { Call(0xc19220,{},{Bits(amount)}); }
    void Use(Slot mode) {
        const U functions[]{0xc19a10,0xc19940,0xc19ae0,0xc19c50};
        Call(functions[mode]);
        Check(Word(0x18f4f84)==items[mode].Address());
        if (mode!=Build) Check(Word(0x18f4f88)==items[mode==Simple?Text:mode==Large?Detail:Caption].Address());
        else for (U i=0;i<8;++i) Check(Word(0x18f4f8c+4*i)==items[Title+i].Address());
    }
    void Assign(const std::string& text) { Set(0xc193a0,text); }
    void Fit() { Call(0xc196e0); }
    void Move(int x,int y) {
        Call(0xc192c0,{anchor.Address()},{U(x),U(y)});
        Check(Byte(Word(0x18f4f84)+0x79)==1);
    }
    void Dump() {
        StateOf();
        Layout group{};
        Call(0xc19380,{P(group.data())});
        Bounds(Read(0x18f4fb4));Bounds(group);
        Bounds(Read(items[Button].Address()+8));
        Bounds(Read(items[Text].Address()+8));
    }
    void Construction() {
        Use(Build);
        Set(0xc19470,"test");
        Set(0xc19540,"description of a unit");
        Set(0xc19610,"00:04");
        Set(0xc19750,"193",t.i&16?t.Color():~0u);
        Set(0xc197e0,"43",t.i&32?t.Color():~0u);
    }
    void Costs() {
        for (auto i:{Text,Title,Role,Mass,Energy,Time}) {
            U p=items[i].Address();
            auto& s=*reinterpret_cast<stats32::Text*>(p+0x7c);
            Cost(s.c_str(),i==Mass || i==Energy?Word(p+0xe8):0);
        }
    }
    void CloseTip() {
        U event[24]{};
        Check(frontend32::Dispatch(0xc19d70,items[Button],event,"closing a strategic panel"));
    }
    void Shutdown() {
        Call(0xc191f0);
        Check(!Word(0x18f4f78) && dropped);
    }
};
inline void Prepare(script32::State& vm) {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    Call(0x1090050);
    hudtooltip::wrapper=P(vm.wrapper);
    frontend32::registration=hudtooltip::Bind;
    HookJump(0xac1100,reinterpret_cast<void*>(hudtooltip::Lua));
    HookJump(0x42a660,reinterpret_cast<void*>(listbox::Measure));
    HookJump(0xb26ad0,reinterpret_cast<void*>(hudtooltip::Load));
    HookJump(0xb26c20,reinterpret_cast<void*>(hudtooltip::Unload));
    HookJump(0xb27250,reinterpret_cast<void*>(hudtooltip::Unbind));
    hudtooltip::Check(!vm.Run(hudtooltip::localization));
}
} // namespace hudtooltip
