#pragma once
#include "spatialtree.h"
#include "../spatialquery_fixture.h"
namespace tree {
template<class T> struct Out {
    T *first=small,*last=small,*capacity=small+2,*original=small;
    T small[2]{};
    ~Out() { if (first!=small) Call(0xefe003,{},{P(first)}); }
    void Record(Digest& h) {
        h.Add(U(last-first));
        h.Add(U(capacity-first));
        h.Data(first,int(last-first)*int(sizeof(T)/4));
    }
};
struct OriginalQuery : Original {
    bool Empty() { return Call(0x534d90,{0,0,0,0,P(db)})&255; }
    void CheckQueries(U flags,const Box& q,const Ray& ray,int i) {
        Digest h;
        h.Add(Empty());
        Out<U> result;
        if (i%2) *result.last++=0;
        Check(Call(0x534de0,{P(&result)},{P(db),flags})==U(result.last-result.first));
        result.Record(h);
        Check(Call(0x534e60,{0,0,0,0,0,P(&result)},{P(db),flags,P(&q)})==U(result.last-result.first));
        result.Record(h);
        Check(Call(0x534eb0,{P(&ray)},{P(db),flags,P(&result)})==U(result.last-result.first));
        result.Record(h);
        Out<Box> debug;
        Call(0x5351e0,{0,0,0,0,P(&debug)},{P(db)});
        debug.Record(h);
        std::printf("%d %08x %u %u\n",i,h.word,U(result.last-result.first),U(debug.last-debug.first));
    }
};
} // namespace tree
