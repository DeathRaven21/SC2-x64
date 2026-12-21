#include "aim_runtime.h"
#include "console.h"

namespace aimtest {
struct Original : OriginalRuntime {
    using OriginalRuntime::OriginalRuntime;
    static inline U type=0;
    U a=0;
    static void Setup() {
        // Leave the game's Lua string table in place for script callbacks.
        console32::PrepareOutput();
        Redirect();
        Call(0x417a30);
        Call(0x420030);
        for (U i=0;i<3;++i) {
            Call(0x1074cd0+64*i);
            auto* c=console32::FindCommand(variables[i]);
            Check(c);
            std::printf("%s %s\n",c->name,c->help);
        }
        Check(Byte(0x1526a1f));
        for (U i=3;i--;) {
            Call(0x10aa050+48*i);
            Check(!console32::FindCommand(variables[i]));
        }
        console32::FinishCommands();
        RegisterTypes();
        type=bptest::Describe(0x1549d94,0x110);
        Check(Call(0x706c20)==type);
        U ref[2]{},temp[0x110/4]{};
        Call(0x70a160,{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        Call(0x70a1e0,{},{ref[0]});
        Call(0x70a1e0,{},{0});
        Call(0x70a200,{},{P(ref),P(temp)});
        Check(ref[0]==P(temp) && ref[1]==type);
        Call(0x70a260,{},{P(temp)});
        Call(0x70a9f0,{},{P(ref),0});
        Check(!ref[0] && ref[1]==type);
    }
    static void Done() {
        bptest::ReleaseType(type);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(type);
        Call(0x706dc0,{0,P(temp)},{0});
        Check(temp[0]==0x131f4a4);
        Call(0x706e20,{0,0,0,0,P(temp)});
        Call(0x706e60);
        for (U f:{0x10aa0e0,0x10aa240,0x10aa600}) Call(f);
        scripttask32::Finish();
    }
    void Configure() {
        const auto& d=data;
        a=Call(0xefe00e,{},{0x110});
        Check(Call(0x707050,{0,w},{a,P(sim),P(d.label),U(d.yaw),U(d.pitch),U(d.bone)})==a);
        Check(Word(a+0x80)==u+4 && Word(a+0x88)==w+0x14 && Word(a+0x74)==P(sim));
        Check(Word(a+0xac)==P(bp) && Word(a+0xb0)==(d.hasPhysics ? P(projectile)+0x1f4:0));
        Check(!Byte(w+0x10d) && Byte(a+0x78) && Byte(a+0xb4) && Word(a+0x30)==P(vm.wrapper));
        U ref[2]{};
        Call(0x706c60,{0,a+16},{P(ref)});
        Check(ref[0]==a && ref[1]==type);
        auto index=Word(a+0xc0);
        Show(index);
        for (U i=0;i<6;++i) Print(Word(a+0xc8+4*i));
        if (index<pose32::Count(previous.p)) {
            U bone=pose32::Bone(previous.p,index);
            float world[]{.8f,0,.6f,0,3,2,4};
            std::memcpy(reinterpret_cast<void*>(bone),world,28);
            Byte(bone+0x60)&=~1u;
        }
        Call(0x706cd0,{a,0,0,0,0,0,Bits(.5f)},{Bits(-.375f)});
        Word(a+0xc0)=~0u;
        Direction(-3);
        Word(a+0xc0)=index;
    }
    void Direction(float speed) {
        V direction{};
        Call(0x708670,{},{a,P(&direction),w+0x5c,P(&speed)});
        Print(direction);Print(speed);
    }
    void Update(Tick t) {
        U j=t.j;
        Byte(a+0xb5)=j==4;
        Byte(a+0xb4)=j!=6;
        Byte(u+0x18c)=j==7;
        Byte(u+0x18d)=j==8;
        Word(u+0x304)=j==9;
        Word(u+0x31c)=j==10 ? 1u<<(15+(data.i&1)):0;
        if (!j) Call(0x6a0b70,{w+0x5c,P(&t.point)});
        else if (j==11 || j==12) {
            Word(w+0x5c)=0;
            Call(0x664000,{w+0x60,0});
        } else {
            Set(e+0xa8,t.point);Set(e+0xc4,t.point-t.velocity);
            Word(w+0x5c)=1;
            Call(0x664000,{w+0x60,j==5 ? 0:e});
        }
        if (Call(0x6a0fb0,{0,0,0,0,w+0x5c})&255) Direction(-1);
        Call(0x706cf0,{a,0,0,0,0,0,Bits(t.offset)});
        if (j) Call(0x707a10,{0,0,0,0,a},
            {Bits(-3.1415927f),Bits(j&1 ? 3.1415927f:2.f),Bits(t.step),Bits(-.7f),Bits(.65f),Bits(t.step*.75f)});
        Call(0x706c90,{a,U(t.delay)});
        if (j==12) Call(0x706ca0,{a,0});
        Call(0x707b10,{0,a});
        Show(Byte(a+4));Show(Call(0x706c80,{a})&255);Show(Byte(a+0xc4));
        Show(Word(a+0xe8));Show(Byte(w+0x10d));Show(Byte(w+0x10e));Show(Byte(w+0x10f));
        Print(*reinterpret_cast<V*>(w+0x80));Print(Word(w+0x8c));
        Print(CallSSE(0x706cb0,{a}));Print(CallSSE(0x706cc0,{a}));
        for (auto where:{a+0xec,a+0xfc,pose32::Bone(pose.p,0)+28,pose32::Bone(pose.p,1)+28})
            Print(*reinterpret_cast<U(*)[4]>(where));
    }
    void Finish() {
        blueprint32::Run(vm,"log=weapon.log");
        Call(0x46f8c0,{},{vm.Get(),P("log")});
        std::printf("%s",reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        if (data.i&1) {
            DropWeapon();
            Check(!Word(a+0x88));
            Call(0x707b10,{0,a});
            Check(!Byte(a+4) && !Byte(a+0xe0));
        }
        Call(0x70b670,{0,a+16},{1});
        if (w) Check(Byte(w+0x10d) && !Word(w+0x14));
        Check(actor[4]==P(actor)+16 && actor[5]==actor[4]);
    }
};
} // namespace aimtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return aimtest::Cases<aimtest::Original>(argc>1?std::atoi(argv[1]):256);
}
