#pragma once
#include "float_fixture.h"
#include <limits>
#include <vector>

namespace lightparticle {
using U=unsigned;
using floats::Bits;
inline constexpr auto name="AddLightParticle";
inline void Require(bool v) { if (!v) std::abort(); }
inline void Emit(U v) { std::printf("%08x",v); }
inline void Texture(U refs,const char* path) { std::printf(" %u[%s]",refs,path); }
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    Driver::Setup();
    floats::Random random{0x74e530};
    for (U k=0;k<n;++k) {
        Driver d;
        float p[]{random.Value(),random.Value(),random.Value()};
        const char* textures[]{"","Fire","a/b","beam_white_01","with a space","test-long-particle-texture.dds"};
        const char* ramps[]{"","light","flow color","ramp_white_01","longer-ramp-value"};
        const char* values[]{"-0","4.625","1e-3","wrong","-18.7tail","0.235"," 99"};
        auto texture=textures[k%6];
        auto ramp=ramps[k/6%5];
        std::printf("%u",k);
        d.Direct(p,texture,ramp,random.Value(),float(k)-24.125f,int(k%17)-2);
        d.Count();
        if (k%7==1) p[k%3]=std::numeric_limits<float>::quiet_NaN();
        std::vector<const char*> args{name};
        if (k&1) args.insert(args.end(),{"texture",texture});
        if (k&2) args.insert(args.end(),{"lifetime",values[k%7]});
        if (k&4) args.insert(args.end(),{"size",values[k/7%7]});
        if (k&8) args.insert(args.end(),{"Size","12","unknown","texture","extra"});
        if (k&16) args.insert(args.end(),{"texture","size","-2.75","lifetime","5.25"});
        d.Execute(args,p);
        d.Count();
        d.Show();
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace lightparticle
