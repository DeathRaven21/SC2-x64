#include "frontend_scene.h"
#include "rule_entities.h"
#include "user_selection.h"
#include "taskcounts.h"
#include "../hudlua_fixture.h"

namespace hudlua {
using frontend32::Word;
using frontend32::Byte;
constexpr U layer=0x18f3aa8;
static bool active;
static U __thiscall Enabled(U) { return active; }
static void __cdecl Input(U state) { Step('L',state&255); }
static void __cdecl Init() { Step('I'); }
static void __cdecl Post() { Step('P');Byte(0x18f3b2c)=0; }
static void __cdecl Close() { Step('Q');Byte(0x18f25ac)=0;Input(0); }
static void __cdecl Research() { Step('R'); }
static void __cdecl RemoveResearch() { Step('X'); }
static void __cdecl Recall() { Step('B'); }
static void __stdcall Cinematic(U set) { Step('N',!set);Byte(0x18f25ac)=set;Input(set); }
static void __stdcall Update(U func) { Check(func==0xbdff60); }
static U Mask(U node,U head) {
    return node==head?0:(1u<<(Word(Word(node+12)+0x1a8)-12))|Mask(Word(node),head)|Mask(Word(node+8),head);
}
static void List(char tag,U set) {
    U head=Word(set+4);
    Step(tag,Word(set+8)*10+Mask(Word(head+4),head));
}
static void __stdcall Selection(U obj,U set) { Check(obj==0x18f3e10);List('S',set); }
static void __stdcall Builders(U set) { List('C',set); }
static void __stdcall Command(U set) { List('M',set); }
static void __stdcall Fire(U) {}
static void __fastcall Show(U on) { Byte(0x18f33d8)=on&255; }
static void __stdcall Slots(U set,U refresh) { Check(!refresh);List('A',set); }
static void __stdcall Highlights(U set) { List('H',set); }
template<class F> static void Hook(U addr,F fn) { HookJump(addr,reinterpret_cast<void*>(fn)); }
static void Prepare() {
    frontend32::Prepare();
    frontend32::focus=[](U item){ Check(!item || item==layer); };
    Hook(0xbdfc00,Init);Hook(0xbdfd10,Post);Hook(0xbdfda0,Close);
    Hook(0xb273f0,Update);Hook(0xb27490,Update);
    Hook(0xbf88b0,Research);Hook(0xbfa710,RemoveResearch);
    Hook(0xbe00e0,Cinematic);Hook(0xbe03a0,Recall);
    Hook(0xbe5ae0,Selection);Hook(0xbd1920,Builders);
    Hook(0xbc84f0,Command);Hook(0xbcbe20,Fire);Hook(0xbc3c30,Show);
    Hook(0xbc8ba0,Slots);Hook(0xc176c0,Highlights);
    static U ops[27]{},owner=P(ops);
    ops[26]=P(reinterpret_cast<void*>(Enabled));
    Word(0x18ca5d0)=P(&owner);
    Word(0x18f24c8)=P(reinterpret_cast<void*>(Input));
}
static void Register(script32::State& vm) {
    constexpr U callbacks[]{0xbe1160,0xbe11e0,0xbe1260,0xbe1320,0xbe13a0,0xbe1460,0xbe16e0,
                            0xbe17b0,0xbe1890,0xbe1910,0xbe19d0};
    for (U i=0;i<11;++i) Call(0x1090ab0+i*16);
    U f=Word(0x1528298);
    for (int i=10;i>=0;--i) {
        Check(f==0x18f3b58+36*U(i) && Word(f+20)==callbacks[i] && !Word(f+24));
        std::printf("%s %s %s\n",reinterpret_cast<const char*>(Word(f+4)),
                    reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
        f=Word(f+16);
    }
    Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
}
static void Script(script32::State& vm,const char* s) {
    if (vm.Run(s)) {
        std::fprintf(stderr,"%s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        std::abort();
    }
    Check(!vm.Top());
}
static void Run(int count) {
    Prepare();
    script32::State vm;
    Register(vm);
    Script(vm,init);
    orders32::Unit units[4];
    for (U i=0;i<4;++i) {
        units[i].Init(12+i);
        orders32::Attach(vm,units[i],users[i]);
    }
    orders32::Detach(units[3]);
    Check(vm.Top()==1); // detached object's table
    Call(0x426690,{},{vm.Get(),1});
    for (int i=0;i<count;++i) {
        Trial t{U(i)};
        std::printf("%d ",i);
        Byte(0x18ca540)=t.Pad();
        Byte(0x18f33d8)=t.Open();
        Byte(0x18f3b2c)=t.Saved();
        active=t.Active();
        Byte(units[2].Address()+0x15d)=(i&32)!=0;
        Script(vm,t.Script().c_str());
        orders32::Selection direct;
        direct.Append(units[0].Address());
        if (i&8) direct.Append(units[1].Address());
        Call(0xbe1120,{0,0,0,0,direct.Address()});
        // Exercise the direct LuaState* overloads as well as the binder entries.
        Byte(0x18f3b2c)=t.Saved();
        U wrapper=P(vm.wrapper);
        Check(Call(0xbe19a0,{wrapper})==1 && vm.Top()==1);
        Check(Word(Word(vm.Get()+0x20)-4)==t.Saved());
        Call(0x426690,{},{vm.Get(),1});
        for (U func:{0xbe12f0,0xbe1430,0xbe11d0,0xbe1250}) Check(Call(func)==1);
        Call(0x46f8c0,{},{vm.Get(),P(t.Open()?"alpha":"nothing")});
        Check(Call(0xbe1780,{wrapper})==1);
        Check(!Call(0xbe1850,{wrapper}));
        Check(!Call(0xbe1a60,{wrapper}));
        Call(0x426690,{},{vm.Get(),1});
        Check(Call(0xbe1900)==1);
        Check(Call(0xbe1390)==1 && !vm.Top());
        State(Byte(0x18f33d8),Byte(0x18f25ac),Byte(0x18f3b54));
    }
    for (U i=0;i<3;++i) orders32::Detach(units[i]);
    Word(0x18ca5d0)=Word(0x18f24c8)=0;
}
} // namespace hudlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
    hudlua::Run(argc>1?std::atoi(argv[1]):512);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
