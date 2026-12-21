#pragma once
#include "blueprint_types.h"
#include "../fxvectors_fixture.h"

namespace fxvectors {
using namespace bvser32;

inline void Setup() {
    Redirect();
    for (U f:{0xb5d550,0xb5e800,0x1065160,0x1065180,0x10651b0,0x1077320,
              0x1077340,0x1077360}) Call(f);
}
inline void Finish() {
    for (U f:{0x10abc80,0x10abcb0,0x10abce0,0x10abd70,0x10abdd0,0x10abe30,
              0x109aa40,0x109aa10,0x109a9b0}) Call(f);
}

inline U New(const char* name) {
    U texture=Call(0xefe00e,{},{0x2c});
    Check(Call(0x4bb340,{},{texture,P(name)})==texture && !Word(texture+4));
    return texture;
}
inline const char* Name(U object) {
    auto* value=reinterpret_cast<reftest::Text*>(object+8);
    return reftest::Data(*value);
}

inline U Index(U type) {
    U index=Call(Slot(type,6),{0,type});
    Check(index==type+0x64);
    return index;
}
inline void Size(U type,U p,U count) {
    U index=Index(type);
    Call(Slot(index,2),{0,index},{p,count});
    Check(Call(Slot(index,1),{0,index},{p})==count);
}
inline U Element(U type,U p,U i) {
    U index=Index(type),ref[2]{};
    Call(Slot(index,0),{0,index},{P(ref),p,i});
    Check(ref[0]==Word(p)+4*i && ref[1]==Lookup(type==0x1939db8?0x151d864:0x152f338));
    return ref[0];
}
inline void Assign(U f,U t,Data d) {
    Size(Lookup(0x154c80c),f,d.Floats());
    Size(Lookup(0x154c830),t,d.Textures());
    U pointers[4]{};
    for (U j=0;j<d.Floats();++j) {
        auto p=Element(Lookup(0x154c80c),f,j);
        Check(!Word(p) && p==Call(0x7392e0,{f,0,j}) && p==Call(0x73be90,{f,0,j}));
        Word(p)=d.Bits(j);
    }
    for (U j=0;j<d.Textures();++j) {
        auto p=Element(Lookup(0x154c830),t,j);
        Check(!Word(p) && p==Call(0x7393a0,{t,0,j}) && p==Call(0x73bea0,{t,0,j}));
        U group=d.Id(j);
        if (!group) continue;
        auto& tex=pointers[group];
        if (!tex) tex=New(d.Name(group).c_str());
        Word(p)=tex;
        ++Word(tex+4);
    }
}
inline void Verify(U f,U t,Data d) {
    Check((Word(f+4)-Word(f))/4==d.Floats() && (Word(t+4)-Word(t))/4==d.Textures());
    for (U j=0;j<d.Floats();++j) Check(Word(Word(f)+4*j)==d.Saved(j));
    U pointers[4]{};
    for (U j=0;j<d.Textures();++j) {
        auto tex=Word(Word(t)+4*j),group=d.Id(j);
        if (!group) { Check(!tex); continue; }
        if (!pointers[group]) pointers[group]=tex;
        Check(tex && tex==pointers[group] && Name(tex)==d.Name(group));
        Check(Word(tex+4)==d.Uses(group));
    }
    if (pointers[1] && pointers[2]) Check(pointers[1]!=pointers[2]);
}
} // namespace fxvectors
