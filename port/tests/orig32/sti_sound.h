#pragma once
#include "engine_stats.h"
#include "../stisound_fixture.h"

namespace sounds {
struct Request {
    stats32::Text name;
    U kind,position[3],extra,army;
    bool hero,flag35;
    U entity;

    void Init(U i) {
        const auto s=Name(i);
        Check(Call(0x781220,{0,0,P(s.c_str()),0,P(this)})==P(this));
        Check(!kind && extra==0xbf800000 && !army && !hero && !flag35 && entity==0xf0000000u);
        Check(name.size==s.size() && !std::memcmp(s.c_str(),name.c_str(),s.size()+1));
        if (i%5==2 && name.size>4) const_cast<char*>(name.c_str())[3]='\0';
        kind=i%6;
        for (U j=0;j<3;++j) position[j]=Float(i,j);
        extra=Float(i,3);
        army=Value(i,4);
        hero=bool(i&1);
        flag35=bool(i&2);
        entity=Value(i,5);
    }
    void Trace() const {
        Payload(name.c_str(),name.size);
        Show(kind);
        for (auto x:position) Show(x);
        Show(extra);
        Show(army);
        Show(hero+256*flag35);
        Show(entity);
    }
    void Destroy(U fn=0x621850) {
        Call(fn,{0,0,0,0,P(this)});
        Check(name.capacity==15 && name.size==0 && !name.small[0]);
    }
};
static_assert(sizeof(Request)==0x3c);
using Queue=stats32::Vector<Request>;
inline void Reset(Queue& q) {
    Call(0x621910,{P(q.begin),0,0,0,0,P(q.end)},{0});
    if (q.begin) Call(0x6219a0,{P(q.begin)});
    q={};
}
} // namespace sounds
