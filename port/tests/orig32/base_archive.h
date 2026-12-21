#pragma once
#include "manager_archive.h"
#include "strategy_manager.h"

namespace strategy32::bases {
inline U type,blueprint,deposit,deposits;
inline bool addRect,addDeposit,addBase;
inline void Register() {
    jobs::Register();
    VerifyHelper(0x18e89b4,0x9200e0,0x9200f0,0x920100,0x921920,0x920130,0x920160);
    if ((addRect=!Lookup(0x15346e0))) Call(0xb703a0);
    if ((addDeposit=!Lookup(0x153bfc8)))
        for (U f:{0x106a8c0,0x106a8e0,0x106a920,0x106a940,0x106aad0}) Call(f);
    if ((addBase=!Lookup(0x1551c98))) Call(0x1083ea0);
    for (U f:{0x10696d0,0x1083ec0,0xb661b0}) Call(f);
    type=Lookup(0x1551c98);
    blueprint=Lookup(0x1538a64);
    deposit=Lookup(0x153bf38);
    deposits=Lookup(0x153bfc8);
    Require(type && blueprint && deposit && deposits && Lookup(0x15346e0));
}
inline void Finish() {
    Call(0x10b6a20);
    if (addBase) Call(0x10b69c0);
    Call(0x10a0170);
    if (addDeposit)
        for (U f:{0x10a2370,0x10a21a0,0x10a2140,0x10a2110,0x10a2100}) Call(f);
    jobs::Finish();
}
inline U New() {
    U p=items::New(type);
    for (U off=0x34;off<=0x48;off+=4) Word(p+off)=0;
    return p;
}
inline void Destroy(U p) {
    for (U off:{0x38,0x3c,0x40}) if (Word(p+off)) jobs::Clear(Word(p+off));
    items::Delete(type,p);
}
inline U NewJob(U j) {
    U p=items::New(jobs::types[j]);
    if (j==3) std::memset(reinterpret_cast<void*>(p+0x58),0,12);
    return p;
}
inline int& Count(U p,const std::string& key) {
    stats32::Text name{};
    Word(P(&name)+24)=15;
    squad32::Text(P(&name),key);
    U at=Call(0x9264e0,{0,P(&name)},{p+0x74});
    if (name.size>=16) Call(0xbbc8a0,{},{P(name.c_str())});
    return *reinterpret_cast<int*>(at);
}
} // namespace strategy32::bases