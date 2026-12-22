#pragma once
#include "entity_spawn.h"
#include "unit_transfer.h"
#include "entity_category.h"
#include "../transferlua_fixture.h"

namespace transferlua {
void Register() {
    spawn32::Prepare();
    reftest::Register();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    for (auto fn:{0x10671e0,0x1070280}) Call(fn);
    unit32::RegisterUnits(false);
    Call(0x106be30);
    for (U f:{0x107b660,0x107b670,0x107b680,0x107b690,0x107dbe0,0x107dbf0,0x107dc00,0x107dc10,0x1080210})
        Call(f);
    for (U f:{0x106f210,0x106f500,0x106a3b0,0x773610,0x773b30,0x774bd0,
              0x1080160,0x1080170,0x1080180,0x1080190,0x107b0d0})
        Call(f);
    for (U f=0x1080580;f<=0x10805c0;f+=16) Call(f);
    rules32::RegisterRules();
    category32::RegisterCategory();
    Call(0x107fdf0);Call(0xb661b0);
}

struct Original : Driver {
    U sides[2]{P(&army),dest},child[1]{guards[0].Entity()};
    explicit Original(const Case& q):Driver(q) {
        if (!n) for (U p=Word(0x152933c);p;p=Word(p+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(table)});
        blueprint32::Set(vm.Get(),table,"unit_methods");blueprint32::Release(table);

        U entity[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d0c,P(entity)});
        blueprint32::Set(vm.Get(),entity,"entity_methods");blueprint32::Release(entity);

        Word(Word(vm.Get())+0x22c)=s;
        Word(s+0x938)=P(sides);Word(s+0x93c)=P(sides+2);
        String(P(&army)+0xc,"FIRST");String(dest+0xc,"SECOND");
        for (auto* v:{methods,target.methods}) {
            v[42]=0x80b750;v[43]=0x80b760;v[44]=0x80b780;v[45]=0x80b790;
        }
        Byte(b+0x18c)=q.Building();
        if (q.Attached()) {
            Word(b+0x1e8)=P(child);
            Word(b+0x1ec)=Word(b+0x1f0)=P(child+1);
        }
    }
    void Category(const char* key,U mask) {
        category32::Category cat{};
        cat.Init();cat.helper=Word(s+0x8cc);
        for (U i=0;i<5;++i) if (mask&(1u<<i)) cat.Add(i);
        U obj[5]{};
        Check(Call(0x5cfae0,{0,P(vm.wrapper)},{P(obj),P(&cat)})==P(obj));
        cat.Reset();
        blueprint32::Set(vm.Get(),obj,key);blueprint32::Release(obj);
    }
    void Transfer(const Case& q) {
        blueprint32::Run(vm,q.Program().c_str());
        if (Spawn::calls) {
            auto& d=Spawn::last;
            Check(d.army==dest && d.bp==P(bp[0]) && !d.builder && !d.data[0]);
            Show(d.flag24);Show(d.flag25);Show(d.mode);Show(d.flag30);
            Show(Bits(d.pose[4]));Show(Bits(d.pose[5]));Show(Bits(d.pose[6]));
        }
        Show(Byte(b+0x744));Show(Byte(b+0x745));Show(Byte(b+0x746));
        Show(Word(dest+0x308));Show(Byte(dest+0x30c));
        Show(Byte(b+0x1a9));Show(Word(proxy+0x1c));
    }
};
} // namespace transferlua
