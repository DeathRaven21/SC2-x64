#pragma once
#include "particlebatch_fixture.h"
#include "beamqueue_fixture.h"

namespace worldtest {
using namespace batchtest;
using beamqueue::BeamData;

inline void Matrix(const void* matrix) { std::printf("K%08x ",Hash(matrix,64)); }
inline void Time(float value) { std::printf("T%08x ",Bits(value)); }
inline void GroupCounts(U p,U r,U t,U b,U skipped,bool hasRefraction) {
    std::printf("G%u/%u/%u/%u/%u/%u ",p,r,t,b,skipped,hasRefraction);
}
inline void Destinations(bool p,bool t) { std::printf("H%u/%u ",p,t); }
inline void DeviceShutdown() { std::printf("X "); }

template<class World>
void Test(World& world,U seed,Random& random) {
    float matrix[16];
    for (float& f:matrix) f=FromBits(random.Next());
    int frame=int(random.Next()%1200)-300;
    if (seed%27==1) frame=2147483647;
    if (seed%27==2) frame=-2147483647-1;
    float fraction=random.Value()/1000;
    float water=float(int(random.Next()%240)-170);
    world.Setup(matrix,water,seed%19!=3);
    auto make=[&](U k,int delta,int blend) {
        Record r(random,k);
        r.values[18]=r.values[21]=water+float(delta);
        r.blend=blend;
        return r;
    };
    auto p=make(seed,0,int(seed%5));
    auto other=make(seed+1,2,int((seed+1)%5));
    auto refraction=make(seed+2,-2,5);
    auto beam=[&]() {
        BeamData b{};
        for (auto& f:b.values) f=random.Value()/300;
        b.parameters[0]=random.Value();
        b.parameters[1]=random.Value();
        b.repeat=random.Value();
        b.blend=int(random.Next()%6);
        b.separate=random.Next()&1;
        for (auto& texture:b.texture) texture=random.Next()%5;
        return b;
    };
    world.Beam(beam());
    world.State();
    if (seed) world.Draw(true,frame,fraction);
    // The sixth skipped frame suppresses particles and trails, including
    // submissions to an existing destination. Beams still use the console gate.
    for (U i=0;i<5;++i) world.Skip();
    world.Add(p,1);
    world.Add(p,2);                         // same key, no destination write
    world.Add(other,1);                     // supplied destination bypasses key
    world.Add(refraction,2);                // separate map, no particle write
    world.Add(other,0);
    world.Add(p,2);                         // previously created map entry
    world.Skip();
    world.Add(other,1);
    world.Add(refraction,0);
    world.Beam(beam());
    world.State();
    world.Refract(frame,fraction,seed&1);
    world.State();
    world.Draw(false,frame,fraction);
    world.State();

    std::vector<Record> records;
    std::vector<BeamData> beams;
    for (U i=0;i<seed%16;++i) {
        int delta=int(random.Next()%7)-3;
        int blend=int(random.Next()%6);
        records.push_back(make(seed+i,delta,blend));
    }
    for (U i=0;i<seed%5;++i) beams.push_back(beam());
    world.All(records,beams);
    world.State();
    world.Draw(true,frame,fraction);
    world.Refract(frame,fraction,!(seed&1));
    world.ClearRefraction();
    world.State();
    world.Refract(frame,fraction,seed&1);
    if (seed%3!=1) world.Reset(seed%3==0);
    blocked^=6;
    world.Add(refraction,0);
    world.Draw(false,frame,fraction);
    world.Draw(true,frame,fraction);
    world.State();
    world.Skip();
    world.Clear();
    world.State();
    world.Verify();
    if (seed%37==2) {
        world.Shutdown();
        world.State();
    }
}

template<class World> int RunWorld(int argc,char** argv) {
    Random random{0x4bf0b0};
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    World world;
    for (int i=0;i<n;++i) {
        Begin(i);
        Test(world,i,random);
        std::puts("");
    }
    world.Finish();
    return 0;
}
} // namespace worldtest
