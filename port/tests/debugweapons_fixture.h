#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace debugweapons {
using U=std::uint32_t;
using Vec=gpg::Vector3;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr unsigned slots=8;
struct Slot {
    Vec offset;
    float minimum,maximum,center,range;
    std::string label;
    bool enabled;
};
struct Case {
    Slot weapons[slots];
    Vec position;
    float rotation[4];
    unsigned color,count;
    bool active,twice;
    explicit Case(unsigned n) {
        floats::Random rng{0x734b70+n};
        auto vector=[&]() { return Vec{rng.Value()*.01f,rng.Value()*.01f,rng.Value()*.01f}; };
        position=vector();
        if (n%4==0) position={};
        for (auto& f:rotation) f=rng.Value()*.001f;
        if (n%3==0) rotation[0]=1,rotation[1]=rotation[2]=rotation[3]=0;
        color=rng.Next();
        count=n%9;
        active=n%7!=2;
        twice=n%5==0;
        for (unsigned i=0;i<slots;++i) {
            auto& w=weapons[i];
            w.offset=vector();
            w.minimum=n%4==1 ? 0.f : rng.Value()*.01f;
            w.maximum=n%31==0 ? 0.f : float(rng.Next()%10000)*.03125f;
            w.center=n%11==0 ? 0.f : rng.Value();
            w.range=n%13==0 ? 180.f : float(rng.Next()%720)*.25f;
            w.enabled=(n+i)%4!=0;
            if (n%17) w.label=std::string((i*n)%41,char('a'+i))+"% "+std::to_string(i);
        }
    }
};
template<class Line,class Label>
void Show(unsigned calls,const Line* lines,unsigned nl,const Label* labels,unsigned nb) {
    static_assert(sizeof(Line)==32);
    std::printf("%u %u %u\n",calls,nl,nb);
    for (unsigned i=0;i<nl;++i) floats::Print(lines[i]);
    std::puts("");
    for (unsigned i=0;i<nb;++i) {
        const auto& label=labels[i];
        floats::Print(label.origin);
        std::printf("%i %08x [%s]\n",label.height,label.color,label.text.c_str());
    }
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Init();
    unsigned count=argc>1 ? std::atoi(argv[1]) : 512;
    for (unsigned i=0;i<count;++i) {
        Case c(i);
        Driver d(c);
        d.Draw();
    }
    Driver::Finish();
    return 0;
}
} // namespace debugweapons
