#pragma once
#include "script_state.h"
#include "statvalues.h"
#include "blueprint_types.h"

namespace marker32 {
using namespace bvser32;
using blueprint32::Check;

struct Mark {
    float x,y,z;
    stats32::Text name;
};
static_assert(sizeof(Mark)==40);

struct Markers {
    U proxy=0;
    Mark *begin=nullptr,*end=nullptr,*cap=nullptr;
    ~Markers() { Call(0x9155b0,{0,0,0,0,P(this)}); }
};
static_assert(sizeof(Markers)==16);

// Use the original category map and lists without invoking the map loader.
struct Utility {
    U words[10]{};
    U obj=P(words);
    explicit Utility(U sim) {
        words[1]=sim;
        U root=Call(0x918ce0);
        words[3]=root;
        Word(root)=Word(root+4)=Word(root+8)=root;
        *reinterpret_cast<unsigned char*>(root+0x21)=1;
        for (U k=0;k<=10;++k) {
            U slot=Call(0x914ad0,{0,obj+8,P(&k)});
            Markers empty;
            Check(Call(0x9155f0,{slot},{P(&empty)})==slot);
        }
        Check(words[4]==11);
    }
    Utility(const Utility&)=delete;
    ~Utility() { Call(0x914bb0,{obj+8}); }
    void Put(U k,float x,float y,float z,const char* name) {
        Call(0x913fc0,{0,obj,0,0,0,P(name)},{k,Bits(x),Bits(y),Bits(z)});
    }
    static U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
};
} // namespace marker32
