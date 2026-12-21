#pragma once
#include "projectile_world.h"
#include "../weaponshot_fixture.h"

namespace projlaunch {
struct WeaponWorld : OriginalWorld {
    weaponunit32::Weapon weapon;
    U w=weapon.Obj(),data[0x3d0/4]{},b=P(data),pose[0x84/4]{},p=P(pose);
    WeaponWorld() {
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Check(!vm.Run(initWeapon));
        Call(0x4fb060,{},{w+0x10});
        Word(w+0x10)=0x137b050;
        scripttask32::Attach(vm,w+0x10,"weapon");
        Word(w+0x44)=sim;Word(w+0x48)=b;Word(w+0x54)=owner.Obj();
        Word(owner.Obj()+0x82c)=P(&p);Word(P(plane)+0xb4)=Bits(4.f);
        Word(w+0x74)=U(-1);SetText(w+0xf0,"Pierce");
        Word(b+0x3bc)=1;
    }
    ~WeaponWorld() {
        Call(0x4034a0,{0,w+0xf0});
        Call(0x4fb400,{},{w+0x10});
    }
    static bool __thiscall Melee(U*) { return false; }
    void Tick() {
        U methods[42]{},vt=P(methods);
        methods[41]=P(reinterpret_cast<void*>(Melee));
        Word(owner.Obj()+0x848)=Word(w+0x50)=P(&vt);
        Word(owner.Obj()+0x740)=2;
        Word(b+0x84)=6;Word(b+0xc8)=Bits(180);
        Word(w+0x7c)=9;Word(w+0x10c)=0x01000101;
        Word(w+0x98)=U(-1);Word(w+0xbc)=Bits(2);Word(w+0xcc)=Bits(10000);Word(w+0xd0)=Bits(100);
        U task[10]{},t=P(task);
        scripttask32::Stage clock;
        Word(w+0x58)=t;
        Check(Call(0x7dcc90,{0,0,0,0,0,w},{t})==t);
        Call(0x408e30,{0,0,0,0,t,P(clock.data)},{0});
        clock.Tick();Show(task[9]);clock.Destroy();
        Call(0x7dcc40,{},{t});
        Word(w+0x58)=Word(w+0x50)=Word(owner.Obj()+0x848)=0;
    }
};
inline void PrepareWeapons() {
    taskcounts32::Prepare();
    bvser32::Redirect();
    Check(!taskcounts32::Count(0x7e71b0));
    entityclass::Prepare(true);
    using namespace spawn32;
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    for (U f:{0x10671e0,0x406860,0x10663a0,0x7dceb0}) Call(f);
    Call(0x107c4e0);
    for (U f=0x107c6c0;f<0x107c980;f+=16) Call(f);
    Call(0x107c980);
}
inline void ShowBindings() {
    using namespace spawn32;
    Call(0x107fdf0);
    for (U p=Word(0x152933c);p;p=Word(p+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                    reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
}
} // namespace projlaunch
