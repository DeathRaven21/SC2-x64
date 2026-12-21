#include "bvser.h"
#include "../massinfo_fixture.h"

namespace massinfo {
using namespace bvser32;
struct Original {
    inline static U t=0;
    static void Setup() {
        Redirect();
        for (U f:{0x1067e70,0x1067e90,0x106ce80,0x63dc60,0x63dc90,0x64c640,0x63dcc0,0x106cea0,0xb661b0}) Call(f);
        t=Call(0x64ce80);
        Check(t==Lookup(0x1541954) && t==0x18d5798);
        Check(Word(t+20)==0x63dc40 && Word(t+28)==0x63dc30);
        Check(Word(t+0x3c)==Word(t+0x40));
        for (int i=0;i<6;++i) Check(!Word(t+0x48+4*i));
        auto* name=reinterpret_cast<const char*>(Call(Slot(t,3),{0,t}));
        std::printf("%s %u %u\n",name,Word(t+8),Word(t+12));
    }
    static void Finish() {
        for (U f:{0x63db80,0x63dbe0}) {
            U copy[26]{};
            Call(0xb5cb00,{0,P(copy)});
            copy[0]=Word(t);
            Call(f,{0,P(copy),0,0,P(copy)},{0});
            Check(copy[0]==0x131f4a4);
        }
        for (U f:{0x10a5260,0x10a5200,0x109d370,0x109d310}) Call(f);
        Check(Word(t)==0x131f4a4);
    }
    static void Save(FILE* file,Data& input) {
        Writer a(file);
        U w=P(&a),p=P(input.data());
        a.Write(t,input.data());
        Call(0x64df10,{0,0,0,0,0,w},{p});
        Check(Call(0x64f920,{0,0,0,0,0,w},{p,0})==w);
        Call(0x650440,{},{w,p,0});
    }
    static void Load(FILE* file) {
        Reader a(file);
        Data v{};
        U r=P(&a),p=P(v.data());
        a.Read(t,v.data());
        floats::Print(v);
        v={};
        Call(0x64deb0,{p,r});
        floats::Print(v);
        v={};
        Check(Call(0x64f8e0,{r},{p,0})==r);
        floats::Print(v);
        v={};
        Call(0x650410,{0,0,0,0,r},{p,0});
        floats::Print(v);
    }
    U v[4]{},p=P(v);
    explicit Original(U capacity) {
        Call(0x64c6a0,{p});
        if (capacity) Check(Call(0x64cb60,{0,0,0,0,capacity,p})&255);
    }
    ~Original() {
        Call(0x64c6b0,{0,0,0,0,p});
        Check(!v[1] && !v[2] && !v[3]);
    }
    void Add(U pos,const Data& item,bool push) {
        Data copy{};
        Call(0x63daf0,{P(copy.data()),P(item.data()),0,0,0,0,item[2]});
        Check(copy==item);
        U address=v[1]+pos*12;
        if (address==v[2] && push) Call(0x64c730,{p},{P(copy.data())});
        else {
            U result=0;
            Check(Call(0x64cb00,{0,0,0,0,0,p},{P(&result),address,P(copy.data())})==P(&result));
            Check(result==v[1]+pos*12);
        }
        U current=Call(0x64c720,{pos,p});
        Check(!std::memcmp(reinterpret_cast<void*>(current),item.data(),12));
    }
    void Sort(int budget) {
        U first=0,last=0;
        Call(0x64c6e0,{P(&first),p});
        Call(0x64c6f0,{P(&last),p});
        Check(first==v[1] && last==v[2]);
        Call(0x64fea0,{},{first,last,U(budget),0});
    }
    void Dump(U size) {
        Check(Call(0x64c700,{p})==size);
        for (U x=v[1];x<v[2];x+=12) {
            floats::Print(*reinterpret_cast<Data*>(x));
            std::putchar(Call(0x63dcf0,{v[1],x}) ? '1' : '0');
        }
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return massinfo::Run<massinfo::Original>(argc,argv,"massinfo32.tmp");
}
