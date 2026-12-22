#pragma once
#include "labeldraw_fixture.h"

namespace editdraw {
using labeldraw::U;
using labeldraw::Bits;
using labeldraw::Measure;
using labeldraw::Check;
using labeldraw::Emit;
struct Case : labeldraw::Case {
    float Descent() const { return Size()*.25f; }
    float Opacity() const { return float(int(i*7%27)-5)/13; }
    float Alpha() const { return float(int(i*19%41)-7)/23; }
    bool Focused() const { return (i>>1)&1; }
    U Selected() const { return Tint()^0x00525a55; }
    U Background() const { return Tint()*701u; }
    U Caret() const { return ~Tint(); }
    int Cursor() const { return int((i*7)%21); }
    int Begin() const { return i%4?int((i*29)%17):0; }
    int End() const { return i%4?Begin()+int((i*31)%14):0; }
    std::string Value() const {
        switch(i%5) {
        case 0: return "Enter your character name";
        case 1: return u8"word Москва 🙂 and 東京";
        case 2: return "short";
        case 3: return "";
        default:return u8"เล่น online 名前";
        }
    }
};
inline void Quad(U texture,const void* a,const void* b,const void* c,const void* d) {
    std::printf(" quad(%08x)",texture);
    for (auto* src:{a,b,c,d}) {
        U words[6];
        std::memcpy(words,src,sizeof(words));
        floats::Print(words);
    }
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Case c{{i}};
        Probe p(c);
        std::printf("%u/%08x",i,p.Color(c.Caret(),c.Opacity()));
        p.Draw();
        std::puts("");
    }
    return 0;
}
} // namespace editdraw