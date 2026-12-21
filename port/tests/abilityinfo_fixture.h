#pragma once
#include "float_fixture.h"
#include <string>

namespace abilityinfo {
using U=uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(bool bound,int activation,int cooldown,int state,bool enabled,bool active,
                 const std::string& name) {
    std::printf("%d/%d/%d/%d/%d%d/",bound,activation,cooldown,state,enabled,active);
    for (unsigned char c:name) std::printf("%02x",c);
    std::putchar(' ');
}

template<class Session>
int Run(int argc,char** argv,const char* path) {
    Session::Setup();
    U n=argc>1?U(std::atoi(argv[1])):512;
    auto* file=std::fopen(path,"w+b");
    if (!file) return 2;
    floats::Random random{0x540060};
    for (U i=0;i<n;++i) {
        const int lengths[]{0,1,4,15,16,17,31,63};
        std::string name(lengths[i%8],char('a'+i%26));
        if (i%3==0 && !name.empty()) name[name.size()/2]=0;
        auto delay=[&] {
            const float values[]{-1,0,.1f,.3f,2.f,99999.f,floats::FromBits(0x7fc00000),
                                 float(random.Next()%1000)*.013f};
            return values[random.Next()%8];
        };
        const float cooldown=delay(),retrigger=delay();
        Session s(name,int(i%4),retrigger,cooldown,i%3!=0);
        int first=(i%9==0)?-1:int(random.Next());
        s.Trace();
        s.Apply(0,i&1);
        s.Apply(1,i%5);
        s.Apply(2,U(first));
        s.Trace();
        s.Apply(4,U(first)+2u);
        s.Trace();
        if (i%4) s.Apply(5,U(first)-7u);
        s.Trace();
        if (i%3) s.Apply(1,(i/4)%5);
        for (int t:{-1,0,1,2,3,4,5,10,20,100,12345,0x7fffffff})
            std::printf("%d",s.CanActivate(int(U(first)+U(t))));
        if (i%7==3) s.Apply(3,0);
        s.Trace();
        s.Copies();
        std::rewind(file);
        s.Save(file,i);
        long size=std::ftell(file);
        Check(size>0);
        std::rewind(file);
        for (long k=0;k<size;++k) std::printf("%02x",std::fgetc(file));
        std::putchar(' ');
        std::rewind(file);
        s.Load(file,i);
        s.Apply(3,0);
        s.Trace();
        std::printf("%d\n",s.CanActivate(3));
    }
    std::fclose(file);
    std::remove(path);
    Session::Finish();
    return 0;
}
} // namespace abilityinfo
