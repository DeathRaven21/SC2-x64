#pragma once
#include "brain_personality.h"
#include "neural.h"
#include "../neuralser_fixture.h"

namespace net32 {
using namespace bvser32;
using neuralser::Require;
inline U layer,net,matrix,layerPtr;
inline void Register() {
    brainperson32::Register();
    if (!Word(0x1938558)) Call(0x5a18f0);
    squad32::CheckHelper(0x18d6f1c,0x6676c0,0x6676d0,0x6676e0,0x668ed0,0x667710,0x667740);
    squad32::CheckHelper(0x18d6f94,0x668a60,0x668a80,0x668aa0,0x668f50,0x668ad0,0x668b00);
    for (U f:{0x106e4a0,0x106e4c0,0x106e500,0x106e520,0x106e560,0xb661b0}) Call(f);
    layer=Lookup(0x15432d4);
    net=Lookup(0x153facc);
    matrix=Lookup(0x1543300);
    layerPtr=Call(0x66d340);
    Require(layer && net && matrix && layerPtr && Lookup(0x153a134));
}
inline void Finish() {
    for (U f:{0x10a6380,0x10a6320,0x10a6230,0x10a61d0,0x10a61a0,0x10a6140}) Call(f);
    brainperson32::Finish();
}
inline void Pointer(U p,bool network=false) {
    U type=network?net:layer,ptr=network?Call(0x634880):layerPtr;
    U slot=0,ref[2]{},target[2]{},temp[2]{};
    Call(network?0x63a8a0:0x66d0a0,{},{P(ref),P(&p)});
    U idx=Call(Slot(ptr,7),{0,ptr});
    Require(idx && Call(Slot(ptr,6),{0,ptr})==idx);
    Require(ref[0]==P(&p) && ref[1]==ptr && Call(network?0x63aa20:0x66dc00,{},{P(ref)})==P(&p));
    Require(Call(network?0x638f60:0x66da40,{P(ref)})==P(&p));
    Require(Call(network?0x638d50:0x66d9f0,{P(&p)})==p && Call(network?0x638d90:0x66da30,{P(&p)})==p);
    reftest::Text text;
    Call(Slot(ptr,4),{0,ptr},{P(&text),P(ref)});
    std::string s(reftest::Data(text),text.size);
    Require(p ? s.front()=='[' && s.back()==']':s=="NULL");
    Require(Call(Slot(idx,1),{0,idx},{P(&p)})==U(!!p));
    Call(Slot(idx,0),{0,idx},{P(target),P(&p),0});
    Require(target[0]==p && target[1]==type);
    Call(network?0x638d60:0x66da00,{p,0,0,0,P(temp)});
    Require(temp[0]==p && temp[1]==type);
    U source[]{p,type,0,0,1};
    Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
    Require(slot==p);
    source[1]=network?layer:net;
    Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
    Require(!slot);
    Call(network?0x637c10:0x66d890,{},{P(temp)});
    Require(temp[0] && temp[1]==ptr);
    Call(network?0x637aa0:0x66d860,{},{temp[0]});
    Call(network?0x637c50:0x66d8d0,{},{P(temp),P(ref)});
    Require(Word(temp[0])==p && temp[1]==ptr);
    Call(network?0x637aa0:0x66d860,{},{temp[0]});
    slot=~0u;
    Call(network?0x637ce0:0x66d960,{},{P(temp),P(&slot)});
    Require(temp[0]==P(&slot) && temp[1]==ptr && slot==~0u);
    Call(network?0x637d10:0x66d990,{},{P(temp),P(&slot),P(ref)});
    Require(temp[0]==P(&slot) && temp[1]==ptr && slot==p);
}
inline void DumpRestored(U p) {
    neural::Print(Word(p+0x24));
    for (U offset:{0x28,0xcc,0x170}) {
        U l=p+offset;
        Require(!Word(l+0x9c) && !Word(l+0xa0));
        for (U k:{4,8,12,0x98}) neural::Print(Word(l+k));
        neural::Print(Word(l+0x94)&0xffff);
        for (U k:{0x10,0x20})
            for (U j=Word(l+k+4);j!=Word(l+k+8);j+=16) neural::DumpFloats(j);
        for (U k=0x30;k<=0x80;k+=16) neural::DumpFloats(l+k);
    }
}
} // namespace net32