#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace commandabilities {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Data {
    explicit Data(U n):bp(n%5?0x120000u+(n%256)*4:0),task(n%7?0x160000u+(n%32)*4:0),
        activation(int(n%1019)-50),cooldown(int(n%301)-19),state(int(n%4)),
        enabled(n&2),active(n&4) {
        switch (n%8) {
            case 0: break;
            case 1: name="hunker";break;
            case 2: name="Hunker";break;
            case 3: name="unitcannon_fire";break;
            case 4: name="1234567890123456";break;
            default: name="ability_"+std::string(n%30+8,'a'+n%20)+std::to_string(n%349);
        }
    }
    U bp,task;
    int activation,cooldown,state;
    bool enabled,active;
    std::string name;
};
inline void Record(U bp,int a,int c,int s,bool e,bool active,const char* text,U task) {
    std::printf(" %x,%d,%d,%d,%u%u,%s,%x",bp,a,c,s,U(e),U(active),text,task);
}

// Steps include empty vectors, both sides of capacity boundaries, inserting
// a member into its own list, then a possibly empty subrange removal.
template<class Engine> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<count;++i) {
        U state=0x67595c51u^i;
        auto next=[&] { state=1664525*state+1013904223; return state^(state>>16); };
        std::printf("%u",i);
        Engine machine;
        U size=i%19;
        for (U k=0;k<size;++k) machine.Append(Data(next()));
        U pos=i%3?next()%(size+1):size;
        U alias=size && i%2?next()%size:size;
        machine.Insert(Data(next()),pos,alias,size);
        machine.Show();
        ++size;
        U first=next()%(size+1);
        U last=first+next()%(size-first+1);
        if (i%5==0) { first=0;last=size; }
        machine.Erase(first,last);
        machine.Show();
        U n=next()%7;
        Data firstValue(next()),secondValue(next());
        machine.Raw(n,firstValue,secondValue);
        machine.Names(i,next()%7);
        machine.Release(i%2);
        std::puts("");
    }
    return 0;
}
} // namespace commandabilities
