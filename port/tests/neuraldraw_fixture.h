#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace neuraldraw {
using U=std::uint32_t;

inline U Bits(float v) { U out;std::memcpy(&out,&v,sizeof(out));return out; }
inline void Record(U x,U y,const char* text,int size,U color) {
    std::printf("%x,%x,%d,%x,[%s] ",x,y,size,color,text);
}
inline void Check(bool ok) { if (!ok) std::abort(); }

template<class Driver> int Run(int argc,char** argv) {
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):1024;
    for (unsigned i=0;i<n;++i) {
        std::printf("%u ",i);
        Driver d;
        U state=0x668060+i;
        auto next=[&] { state=1664525*state+1013904223;return state; };
        auto rnd=[&] { return float(int(next()%401)-200)*.03125f; };
        for (unsigned j=0;j<i%7;++j) {
            float x=rnd(),y=rnd();
            std::string name(j==1?15:j==2?16:next()%65,char('a'+j));
            auto color=next();
            d.Text(x,y,name,int(next()%36),color);
        }
        d.All();
        for (unsigned j=0;j<i%4+1;++j) {
            std::string name=std::string(1,"zaMr"[j])+"_"+std::string(next()%41,'n');
            std::vector<float> errors;
            unsigned count=next()%14;
            for (unsigned k=0;k<count;++k) {
                const float probes[]={0.f,-.0f,.05f,-.05f,std::nextafter(.05f,0.f),
                                      std::nextafter(-.05f,0.f),.04999f,-.04999f,rnd(),-.00001f,3.03125f,-3.03125f};
                errors.push_back(probes[(k+i)%12]);
            }
            d.Add(j,name,errors);
        }
        d.All();
        d.Column(int(i%11)-3);
        d.Dump();
        std::putchar('\n');
    }
    return 0;
}
} // namespace neuraldraw