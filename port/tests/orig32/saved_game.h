#pragma once
#include "bvser.h"
#include "ref_view.h"
#include "../saveheader_fixture.h"

namespace saveheader {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;

inline void Register() {
    bvser32::Redirect();
    for (U f:{0xb5ea60,0x1068a30,0x106a780,0x106a7a0,0x106a7e0,0x106a800,
              0x106a840,0x106a860,0x106a8a0,0x108cf00,0x108cf20,0x108cf60,
              0x108cf80,0x108cfe0}) Call(f);
}
inline void Finish() {
    for (U f:{0x10bddb0,0x10bdd50,0x10bdcf0,0x10bdcc0,0x10bdc60}) Call(f);
}
inline void Assign(U p,const std::string& s) {
    Call(0x405770,{0,p},{P(s.data()),U(s.size())});
}
inline std::string Text(U p) {
    auto& s=*reinterpret_cast<const reftest::Text*>(p);
    return {reftest::Data(s),s.size};
}

struct NewLaunch {
    U p=0;
    void Init(U i) {
        auto type=Lookup(0x153bbe0);
        U ref[2]{};
        Call(Word(type+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        p=ref[0];
        Assign(p+0xc,Name(i,24));
        Assign(p+0x28,Name(i,25));
        Word(p+0xb0)=Seed(i);
    }
    NewLaunch()=default;
    NewLaunch(const NewLaunch&)=delete;
    ~NewLaunch() {
        if (p) Call(Word(Lookup(0x153bbe0)+0x50),{},{p});
    }
};
struct Header {
    U fields[0x58/4]{};
    Header() { Check(Call(0xa77620,{},{P(this)})==P(this)); }
    Header(const Header&)=delete;
    ~Header() { Call(0xa77680,{},{P(this)}); }
    void Fill(U i,U launch) {
        U p=P(this);
        Word(p)=FileVersion(i);
        Assign(p+4,Name(i,21));
        Word(p+0x20)=Focus(i);
        Assign(p+0x34,Name(i,22));
        Word(p+0x50)=launch; // Borrowed from NewLaunch during the write.
        Check(!Word(p+0x54));
        U type=Lookup(0x1570198),idx=Call(Slot(type,6),{0,type});
        for (U count:{Count(i)/2,Count(i)+3,Count(i)}) {
            Call(Slot(idx,2),{0,idx},{p+0x24,count});
            Check(Call(Slot(idx,1),{0,idx},{p+0x24})==count);
        }
        for (U j=0;j<Count(i);++j) {
            U ref[2]{};
            Call(Slot(idx,0),{0,idx},{P(ref),p+0x24,j});
            Check(ref[0]==Word(p+0x28)+28*j && ref[1]==Lookup(0x1570124));
            Assign(ref[0],Name(i,j));
        }
    }
    void Verify(U i) const {
        U p=P(this);
        Check(Word(p)==FileVersion(i) && Word(p+0x20)==Focus(i));
        Check(Text(p+4)==Name(i,21) && Text(p+0x34)==Name(i,22));
        Check(Word(p+0x2c)-Word(p+0x28)==28*Count(i));
        for (U j=0;j<Count(i);++j) Check(Text(Word(p+0x28)+28*j)==Name(i,j));
        U launch=Word(p+0x50);
        Check(bool(launch)==HasOriginal(i));
        if (launch) {
            Check(Call(Slot(launch,1),{0,launch})==launch);
            Check(Text(launch+0xc)==Name(i,24) && Text(launch+0x28)==Name(i,25));
            Check(Word(launch+0xb0)==Seed(i));
        }
    }
};
static_assert(sizeof(Header)==0x58);
} // namespace saveheader
