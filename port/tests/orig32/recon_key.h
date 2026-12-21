#pragma once
#include "army_archive.h"

namespace reconkey32 {
using namespace bvser32;

inline void Register() {
    armyserde32::Register();
    for (U f:{0x67ca90,0x681610}) {
        auto p=Call(f);
        blueprint32::Check(p==0x18d7954 && Word(p+12)==0x67ca60 && Word(p+16)==0x67ca70);
        Call(f==0x67ca90 ? 0x67cac0:0x67caf0);
        blueprint32::Check(Word(p+4)==p+4 && Word(p+8)==p+4);
    }
    for (U f:{0x106f2e0,0x106f300,0x106f520,0x106f540,0xb661b0}) Call(f);
}
inline void Finish() {
    if (Word(0x19364cc)&1) Call(0x10a6b30);
    if (Word(0x19364ec)&1) Call(0x10a6b60);
    for (U f:{0x10a6c50,0x10a6cb0,0x10a69a0,0x10a6940}) Call(f);
    armyserde32::Finish();
}

struct Database {
    U words[0x100/4]{};
    U p=P(words);
    Database() { blueprint32::Check(Call(0x67cea0,{},{p})==p); }
    Database(const Database&)=delete;
    ~Database() { Call(Slot(p,0),{0,p},{0}); }
};

struct References {
    unit32::Entity sources[2];
    unit32::Entity contacts[3];
    References() { for (auto& b:contacts) Word(b.Obj())=0x136715c; }
    U Source(U k) const { return k ? sources[k-1].Obj()+4 : 0; }
    U Contact(U k) const { return k ? contacts[k-1].Obj() : 0; }
    void Bind(U a,bool read) {
        for (U i=0;i!=5;++i) {
            U ref[]{i<2 ? sources[i].Obj():contacts[i-2].Obj(),Lookup(i<2 ? 0x1543018:0x1544cf8)};
            if (read) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void Add(U p,U id,U source,U contact) {
        U head=Source(source);
        U pair[4]{head,head ? Word(head):0,id,Contact(contact)},result[2]{};
        if (head) Word(head)=P(pair);
        if (contact&1) {
            Call(0x682df0,{p+4},{P(result),P(pair)});
            blueprint32::Check(result[1]&255);
        } else Call(0x6816a0,{P(pair),0,0,0,P(result)},{p+4});
        blueprint32::Check(Word(result[0]+20)==id && Word(result[0]+24)==pair[3]);
        if (head) {
            U link=head;
            while (Word(link)!=P(pair)) link=Word(link)+4;
            Word(link)=pair[1];
        }
    }
};
} // namespace reconkey32
