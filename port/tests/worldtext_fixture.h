#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace worldtext {
using U=std::uint32_t;
using Vec=gpg::Vector3;
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Item>
void Print(const Item& s) {
    floats::Print(s.origin); floats::Print(s.x); floats::Print(s.y);
    floats::Print(s.height); floats::Print(s.color);
    std::puts(s.text.c_str());
}
template<class Driver>
int Run(int argc,char** argv) {
    Driver::Init();
    unsigned count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random rng{0x730920};
    auto vec=[&] { return Vec{rng.Finite(),rng.Finite(),rng.Finite()}; };
    const unsigned lengths[]={0,1,7,15,16,17,32,81,137};
    for (unsigned n=0;n<count;++n) {
        Driver d((n&1) ? 20 : 0);
        unsigned size=3+n%9;
        for (unsigned i=0;i<size;++i) {
            Vec o=vec(),x=vec(),y=vec();
            if (i%5==0) o.x=floats::FromBits(0x7f801002u+i);
            if (i%3==0) y.y=floats::FromBits(0xff800000);
            std::string text(lengths[(n+i)%9],char('a'+i));
            if ((n+i)%7==0 && !text.empty()) text[text.size()/2]=0;
            U color=rng.Next();
            d.Append(o,x,y,text.c_str(),int(rng.Next()),color);
        }
        for (unsigned i=0;i<4;++i,++size) {
            unsigned where=i==0 ? size : i==1 ? 0 : rng.Next()%(size+1);
            d.Insert(where,rng.Next()%size);
        }
        d.Show(size,n);
        d.Clear();
        d.Append({1,2,3},{4,5,6},{7,8,9},"again",-15,0xc0804020);
        d.Show(1,n);
    }
    Driver::Finish();
    return 0;
}
} // namespace worldtext
