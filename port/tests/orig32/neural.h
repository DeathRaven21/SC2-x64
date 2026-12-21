#pragma once
#include "bvser.h"
#include "../neural_fixture.h"

namespace neural {
using bvser32::Word;

struct Vector {
    U proxy=0,begin=0,end=0,capacity=0;
    Vector()=default;
    Vector(const Row& row) {
        if (row.empty()) return;
        U size=U(row.size()*4);
        begin=Call(0xefe00e,{},{size});
        end=capacity=begin+size;
        std::memcpy(reinterpret_cast<void*>(begin),row.data(),size);
    }
};

inline void DumpFloats(U vector) {
    U start=Word(vector+4),last=Word(vector+8);
    Print((last-start)/4);
    for (;start!=last;start+=4) Print(Word(start));
}
inline void DumpNetwork(U net) {
    Print(Word(net+0x24));
    for (U offset:{0x28,0xcc,0x170}) {
        auto p=net+offset;
        for (U k:{4,8,12,0x90,0x98}) Print(Word(p+k));
        Print(Word(p+0x94)&0xffff);
        Check(Word(p+0x9c)==(offset==0x28 ? 0:p-0xa4));
        Check(Word(p+0xa0)==(offset==0x170 ? 0:p+0xa4));
        for (U k:{0x10,0x20}) {
            U start=Word(p+k+4),last=Word(p+k+8);
            Print((last-start)/16);
            for (;start!=last;start+=16) DumpFloats(start);
        }
        for (U k=0x30;k<=0x80;k+=16) DumpFloats(p+k);
        std::puts("");
    }
}

struct Network {
    U data[0x214/4]{},sim[0xb70/4]{},rng[625]{};
    U p=P(data);
    Network() {
        sim[0x924/4]=P(rng);
        Check(Call(0x6678b0,{},{p})==p && data[0]==0x1365eec);
    }
    Network(const Network&)=delete;
    ~Network() { Call(0x667a30,{},{p}); }
    void Init(U seed,U inputs,U hidden,U outputs) {
        Call(0x411580,{seed,0,P(rng)});
        Call(0x667770,{0,0,0,0,0,p},{P(sim),0,0x74736554,0,0,0,4,15,inputs,hidden,outputs});
        Check(data[1]==P(sim) && !std::strcmp(reinterpret_cast<char*>(data+3),"Test"));
    }
    void Options(bool linear,bool plain) {
        for (U offset:{0x28,0xcc,0x170}) {
            Word(p+offset+0x90)=0;
            Word(p+offset+0x94)=0;
            Word(p+offset+0x98)=0;
        }
        Call(0x667ec0,{p});
        Call(0x667ef0,{unsigned(linear),p});
        if (!plain) Call(0x667f10,{p});
    }
    void Input(int i,float value) { Call(0x667b00,{U(i),p,0,0,0,0,Bits(value)}); }
    void Target(int i,float value) { Call(0x667c10,{U(i),p,0,0,0,0,Bits(value)}); }
    void Weights(const Row& a,const Row& b,const Row& c,const Row& d) {
        Vector v(a),w(b),x(c),y(d);
        Call(0x667f50,{0,0,0,0,0,p},{0,v.begin,v.end,v.capacity,0,w.begin,w.end,w.capacity,
                                      0,x.begin,x.end,x.capacity,0,y.begin,y.end,y.capacity});
    }
    void Forward() { Call(0x667c30,{0,0,0,0,p}); }
    void Back() {
        Call(0x6670f0,{0,p+0x28});
        Call(0x667350,{p+0x170});
        Call(0x667c60,{0,0,0,0,p});
    }
    void Train(const Row& a,const Row& b,int count) {
        Vector i(a),t(b);
        Call(0x667c90,{0,0,0,0,p},{0,i.begin,i.end,i.capacity,0,t.begin,t.end,t.capacity,U(count)});
    }
    void Sample() {
        U n=data[0x174/4];
        for (int i=-1;i<=int(n);++i) Print(CallSSE(0x667be0,{U(i),p}));
        Print(Call(0x667da0,{0,0,p}));
        Print(CallSSE(0x667e40,{0,p}));
        Vector out;
        Check(Call(0x667b20,{},{p,P(&out)})==P(&out));
        DumpFloats(P(&out));
        if (out.begin) Call(0xbbc8a0,{},{out.begin});
        std::puts("");
    }
    void Dump() {
        Print(rng[624]);
        DumpNetwork(p);
    }
    void Clear() { Call(0x667ad0,{0,0,0,0,0,p}); }
};
} // namespace neural
