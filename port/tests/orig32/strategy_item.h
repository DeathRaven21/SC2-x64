#pragma once
#include "strategy_archive.h"
#include "condition_task_archive.h"
#include "../strategyitem_fixture.h"

namespace strategy32::items {
using strategyitem::Plan;
using Row=Vector<U>;
using Groups=Vector<Row>;
inline U item,row,groups,number;

inline void Register() {
    VerifyHelper(0x18e966c,0x9481c0,0x9481d0,0x9481e0,0x949ea0,0x948210,0x948240);
    for (U f:{0x1084c80,0x1084e00,0xb661b0}) Call(f);
    item=Lookup(0x1551c74);
    row=Lookup(0x1566330);
    groups=Lookup(0x1566368);
    number=Lookup(0x151cb20);
    Require(item && row && groups && number && Call(0x94d120)==groups);
}
inline void Finish() {
    Call(0x10b7ec0);
    Call(0x10b7c80);
}
inline U New(U type) {
    U ref[2]{};
    Call(Word(type+0x48),{},{P(ref)});
    Require(ref[0] && ref[1]==type);
    return ref[0];
}
inline void Delete(U type,U p) { Call(Word(type+0x50),{},{p}); }
inline Groups& Rows(U p) { return *reinterpret_cast<Groups*>(p+0x4c); }
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline std::string Text(U p) {
    auto& t=*reinterpret_cast<stats32::Text*>(p);
    return {t.c_str(),t.size};
}
inline void Fill(U p,Plan d,U brain,U spec) {
    Word(p+4)=d.Brain()?brain:0;
    squad32::Text(p+8,d.Name());
    squad32::Text(p+0x24,d.Base());
    Word(p+0x40)=U(d.Priority());
    Byte(p+0x44)=d.Valid();
    Byte(p+0x45)=d.Shared();
    Word(p+0x48)=d.Spec()?spec:0;
    Word(p+0x5c)=U(d.Instances());
    Word(p+0x60)=U(d.Starts());
    auto& list=Rows(p);
    list.Resize(groups,5);
    list.At(groups,row,0).Resize(row,2);
    list.Resize(groups,d.Count());
    for (U j=0;j<d.Count();++j) {
        auto& r=list.At(groups,row,j);
        r.Resize(row,d.Width(j));
        for (U k=0;k<d.Width(j);++k) r.At(row,number,k)=d.Value(j,k);
    }
}
inline void CheckGroups(Groups& list,Plan d) {
    list.CheckSize(groups,d.Count());
    for (U j=0;j<d.Count();++j) {
        auto& r=list.At(groups,row,j);
        r.CheckSize(row,d.Width(j));
        for (U k=0;k<d.Width(j);++k) Require(r.At(row,number,k)==d.Value(j,k));
    }
}
inline void CheckItem(U p,Plan d,U brain,U spec) {
    Require(Word(p+4)==(d.Brain()?brain:0) && Word(p+0x48)==(d.Spec()?spec:0));
    Require(Text(p+8)==d.Name() && Text(p+0x24)==d.Base() && Word(p+0x40)==U(d.Priority()));
    Require(Byte(p+0x44)==d.Valid() && Byte(p+0x45)==d.Shared());
    Require(Word(p+0x60)==U(d.Starts()) && Word(p+0x5c)==U(d.Instances()));
    CheckGroups(Rows(p),d);
}
} // namespace strategy32::items
