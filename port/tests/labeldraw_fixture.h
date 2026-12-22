#pragma once
#include "float_fixture.h"
#include <array>
#include <string>

namespace labeldraw {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Case {
    U i;
    int Left() const { return int(i%129)-39; }
    int Right() const { return Left()+int(i%327)+31; }
    int Top() const { return int(i%99)-17; }
    int Height() const { return int(i*173%245); }
    float Size() const { return 7.25f+float(i*13%17)*1.25f; }
    float Ascent() const { return Size()*.75f; }
    U Shadow() const { return i%3; }
    U Tint() const { return (i+19)*32764371; }
    int Horizontal() const { return i%4; }
    int Vertical() const { return i/4%4; }
    bool Scrolling() const { return i&16; }
    float Speed() const { return float(int(i*37%13)-5)*.5f; }
    float Elapsed() const { return float(int(i%32)-4)*.25f; }
    int Count() const { return i%12; }
    int First() const { return i/3%16; }
    float Offset() const { return float(int(i%19)-7)*.5f; }
    float Page() const { return float(int(i%7)-3)*.25f; }
    std::string Line(int n) const {
        return n%3==2?"Label with a long name "+std::to_string(n):n%3==1?"":"item"+std::to_string(n);
    }
};
inline void Emit(const char* value,float x,float y,U color) {
    std::printf(" [%s,%08x,%08x,%08x]",value,Bits(x),Bits(y),color);
}
inline float Measure(const char* text) {
    std::printf(" w[%s]",text);
    return float(std::strlen(text))*3.125f;
}
inline void State(int first,int page,const std::array<float,4>& range) {
    std::printf(" %d/%d ",first,page);
    floats::Print(range);
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Case c{i};
        std::printf("%u",i);
        Probe p(c);
        p.Draw();
        p.Report();
        p.Bottom();p.Report();p.Draw();
        p.Pages(c.Page());p.Report();
        p.Top();p.Report();
        p.Lines(c.Offset());p.Report();
        p.To(c.Offset()+4);p.Report();
        p.Draw();
        std::puts("");
    }
    return 0;
}
} // namespace labeldraw