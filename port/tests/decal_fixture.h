#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>

namespace decal {
using U=std::uint32_t;
using F=std::array<float,3>;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline U Bits(float v) { U n;std::memcpy(&n,&v,4);return n; }
inline U trial,tick,h;
inline void Add(U v) { h=(h^v)*16777619u; }
inline void Name(const std::string& text) {
    Add(U(text.size()));
    for (unsigned char c:text) Add(c);
}
inline void Trace() { std::printf(" %08x",h);h=2166136261u; }
inline U Armies() { return 1+trial%4; }
inline bool Civilian(U i) { return ((trial+17*i)%11)==0; }
inline U Index(U i) { return trial%13 ? i:(i+1)%Armies(); }
inline U Allies(U i) {
    U n=((trial*5+i*7+11)&15u);
    return trial%3 ? (n|(1u<<i)):n;
}
inline bool Fog(U i) { Add(9000+i);return (trial+i)%3!=0; }
inline U Visibility(U which,int x0,int z0,int x1,int z1,float elevation,U requested) {
    for (U v:{10000+which,U(x0),U(z0),U(x1),U(z1),Bits(elevation),requested}) Add(v);
    return (tick+which+trial+U(x1))%5 ? 0u : (trial%2 ? 8u : 2u);
}

struct Input {
    F pos,size,rotation;
    std::string texture,secondary,type;
    U owner,order,expiry;
    float lod;
    bool limited;
    explicit Input(U index) {
        U n=trial*13+7*index;
        pos={float(int(n%45)-20)*.5f,float(int(n%7)-6)*.3f,float(n%30)*1.25f};
        size={float(int(n%50)-20),float(n%5),float(n%15)*.25f};
        rotation={.25f,(n%5) ? float(int(n%100)-50)*.12f : 0.f,1};
        texture=std::string(index&1 ? "x":"textures/a-long-name-")+std::to_string(n);
        secondary=index%3 ? "" : "an optional second texture";
        type=(index&1) ? "Albedo":"test decal type string";
        owner=index%3==0 ? ~0u:n%Armies();
        order=n;expiry=index%3==0 ? 0 : index%3==1 ? tick+4:tick+16;
        lod=float(n%60);limited=(n%4)<2;
    }
};

template<class Driver> int Run(U n) {
    for (trial=0;trial<n;++trial) {
        tick=0;
        std::printf("%u",trial);
        h=2166136261u;
        {
            Driver driver;
            for (U j=0;j<7;++j) driver.Create(Input(j));
            if (trial%17==1 && trial%9) {
                for (U j=0;j<80;++j) {
                    Input item(j+7);
                    item.expiry=j<32 ? 6 : 1+(j*13+trial)%24;
                    driver.Create(item);
                }
                for (U j=7;j<39;j+=3) driver.Remove(j);
                driver.Remove(~0u);
            }
            driver.Snapshot();
            Trace();
            const U end=trial%9 ? 20:108;
            for (tick=0;tick<end;++tick) {
                if (tick==1) driver.Remove(trial%7);
                if (tick==2) driver.Remove(6);
                if (tick==4 || tick==7 || tick==104) driver.Create(Input(tick+8));
                U f=(tick+trial)%(Armies()+1);
                driver.Step(f==Armies()?~0u:f);
                driver.Snapshot();
                if (tick%5==2) driver.Exchange();
                if (tick<20 || tick%13==0) Trace();
            }
            driver.Exchange();
            Trace();
        }
        Driver::Check();
        std::puts("");
    }
    return 0;
}
} // namespace decal
