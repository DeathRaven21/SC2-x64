#pragma once
#include "float_fixture.h"
#include "mauieditdraw_fixture.h"
#include "../include/gpg/Geometry.h"

namespace econpass {
using mauitest::Check;
using mauitest::U;
using mauitest::geometry;
using floats::Print;
constexpr U Count=6;
constexpr const char* script=R"(
root={}
imports=0
local delegate=import
function import(path)
    if path~='/lua/ui/game/econoverlayparams.lua' then return delegate(path) end
    imports=imports+1
    return {EconOverlayParams={
      positiveColor='12345678',negativeColor='A71234EF',
      leftTexture='1.dds',midTexture='2.dds',rightTexture='3.dds',
      fontName='Ledger',fontSize=17,energyTopOffset=-1.25,massTopOffset=15.875}}
end
)";
struct Unit {
    gpg::Vector3 prev,position;
    bool dead,mesh;
    float limit,production[2],request[2];
};
struct Sample {
    U index,step;
    bool hide,floating;
    gpg::Vector4 scaled;
    float w,h,fraction,duration;
    Unit units[Count];
};
inline void CaptureLabel(U color,const char* text,gpg::Vector3 position) {
    std::printf("%08x '%s' ",color,text);
    Print(position);
}
inline void Texture(U slot,U w,U h) {
    Check(slot>=1 && slot<=3);
    geometry.Word(slot);
    geometry.Word(w);geometry.Word(h);
}
inline void Technique(const char* name) {
    Check(!std::strcmp(name,"TAlphaBlendLinearSampleNoDepth"));
    std::printf("T");
}
template<class Host> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    floats::Random rng{0xf7a7d};
    constexpr float values[]={0,1,-1,.999f,-.999f,.015f,-.015f,.625f,
                              -.75f,1234.75f,-645.25f,1.e11f,.05f,.125f};
    for (U i=0;i<n;++i) {
        Host host;
        Sample s{};
        s.index=i;
        s.w=899.75f+float(i%4);s.h=614.25f;
        s.scaled={3.5f,-2.f,11.f,4.5f};
        for (U j=0;j<Count;++j) {
            auto& u=s.units[j];
            auto coord=[&]{ return rng.Value()/900; };
            u.position={coord(),coord(),coord()};u.prev={coord(),coord(),coord()};
            u.mesh=j!=1;u.dead=j==2;
            u.limit=j==3 ? -100.f:j==4 ? 4.5f:100.f;
            if (j==4 && (i&1)) u.position={0,0,0};
            for (U k=0;k<2;++k) {
                u.request[k]=j==0?0.f:float(rng.Next()%7)*.25f;
                u.production[k]=u.request[k]+(j==5?0.f:values[rng.Next()%14]);
            }
        }
        for (U step=0;step<5;++step) {
            s.step=step;
            s.hide=i%29==0 || (!step && i%3==2);
            s.floating=(i&1) ^ (step==4 && i%7==0);
            const float fractions[]={0,.5f,.5f,.25f,1};
            s.fraction=fractions[step];
            s.duration=step>2?.04f:i%3==0?.05f:i%3==1?.1f:1.f;
            if (step==3 && (i&2)) {
                s.units[0].request[0]=s.units[0].request[1]=1.e12f;
            }
            geometry={};
            std::printf("%x.%x:",i,step);
            host.Render(s);
            std::printf(" %u %08x\n",geometry.count,geometry.h);
        }
        host.End();
    }
    return 0;
}
} // namespace econpass
