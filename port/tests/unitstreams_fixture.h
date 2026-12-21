#pragma once
#include "scm_fixture.h"
#include <array>

namespace streams {
using namespace scmtest;
using floats::Bits;
inline unsigned api,allocated,lightCount;
inline void Created(U index,U count,U stride) {
    Check(index==++allocated);
    std::printf(" +%u/%u/%u",index,count,stride);
}

struct Bytes {
    U id=0,capacity=0;
    Data data;
    U stride=0;
    Bytes(U count,U step) : id(allocated+1),capacity(count),stride(step) {
        Check(count && (step==16 || step==44));
        Created(id,count,stride);
    }
    void* Lock(U offset,U n,U flags) {
        Check(!offset && flags==1 && n<=capacity*stride && n%stride==0);
        data.assign(n,char(0xa5));
        return data.data();
    }
    void Unlock() {
        // The x86 formatter copies one unused byte and two uninitialized
        // light indices in unlit passes. Compare every defined byte. The
        // port deliberately zeroes these padding lanes on every upload.
        if (stride==44) {
            for (std::size_t i=0;i<data.size();i+=stride)
                for (unsigned j=lightCount?3:1;j<4;++j) {
#ifdef _WIN64
                    Check(!data[i+j]);
#else
                    data[i+j]=0;
#endif
                }
        }
        std::printf(" %u[",id);
        Words(data.data(),data.size());
        std::printf("]");
    }
};
struct UV { float values[6]; U id; };
struct Light { float position[3]; float radius; U index; };
struct Instance {
    float root[7],scale,health,effect;
    U count;
    UV uv[4]{};
    Light lights[2]{};
    std::array<float,96> palette{};
    std::array<float,3> Scale() const {
        if (trial%3==2) return {scale,scale,scale};
        return {scale,scale*.25f,scale*-1.5f};
    }
    Instance(U frame,U member,U rows) {
        floats::Random rng{0x9d8700+trial*1237+frame*107+member};
        auto value=[&] { return rng.Value()/64.f; };
        scale=std::abs(value())+.1f;
        health=value();
        effect=value();
        for (auto& x:root) x=value();
        count=rng.Next()%5;
        for (U i=0;i<count;++i) {
            for (float& x:uv[i].values) x=value();
            uv[i].id=rng.Next();
        }
        for (auto& lamp:lights) {
            for (auto& x:lamp.position) x=value();
            lamp.radius=(rng.Next()%7)?std::abs(value()):0;
            lamp.index=rng.Next()&255;
        }
        for (U i=0;i<rows*12;++i) palette[i]=value();
    }
};
struct Sample {
    U rows=1+trial%8;
    U step=(trial/4)%6;
    U materials=1+trial%5;
    U maxTriangles=317+(trial%189);
    bool animated=trial%3!=1;
    bool AnimatedUV(U i) const { return ((trial*7+3*i)%4)!=1; }
    U rotations=trial%9 ? 2u:9u;
    unsigned Count(U frame) const {
        return (trial%29==17 ? 76u : 1u+trial%6)+(frame==1 || frame==5 ? 6:0);
    }
    float Fraction(U frame) const { return ((trial+frame)%21)*.0625f; }
    U Lights(U frame) const { return (trial+frame)%3; }
};

template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])) : 768;
    for (trial=0;trial<n;++trial) {
        Generate(trial);
        api=1+(trial&1);
        allocated=0;
        Sample s;
        std::printf("%u",trial);
        {
            Driver d(s);
            for (U frame=0;frame<s.rotations;++frame) {
                std::printf(" @%u",frame);
                lightCount=s.Lights(frame);
                d.Submit(s,frame);
            }
        }
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace streams
