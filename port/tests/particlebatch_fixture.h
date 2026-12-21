#pragma once
#include "particle_stream_fixture.h"

namespace batchtest {
using namespace streamtest;
struct Record {
    float values[28];
    U textures[3];
    int features,blend,depth;
    bool drag,distortion;
    Record(Random& r,U n) {
        for (float& f:values) f=r.Value();
        for (U j=10;j<=15;++j) values[j]=float(int(r.Next()%28)-9)*0.25f;
        for (U j=0;j<3;++j) textures[j]=(n>>(2*j))%5;
        features=int(n%16);
        blend=int(n%7);
        depth=int(n%4);
        drag=n&1;
        distortion=n&2;
        if (r.Next()%17==0) {
            U nan=0x7f800375u;
            std::memcpy(values+r.Next()%28,&nan,4);
        }
    }
};

inline void Drawn(bool particle,bool trail) { std::printf("D%u/%u ",particle,trail); }
inline void Pending(U n,const void* p,U bytes) {
    std::printf("P%u/%08x ",n,n ? Hash(p,bytes) : 0);
}
inline void Page(U first,U written,U capacity) { std::printf("A%u/%u/%u ",first,written,capacity); }
inline void Available(U small,U large,U trails) { std::printf("B%u/%u/%u ",small,large,trails); }

template<class Batch,class World>
void Test(World& world,U seed,Random& r) {
    bool drain=seed%53==1;
    if (drain) world.Drain();
    {
        Record initial(r,seed);
        Batch b(world,initial,seed);
        auto add=[&](U count) {
            for (U j=0;j<count;++j) b.Add(Record(r,seed));
            b.State();
        };
        auto draw=[&](int frame) {
            b.Draw(frame,(seed%3)!=0,seed&1);
            b.State();
        };
        int frame=int(r.Next()%300)-120;
        if (seed%47==1) frame=2147483647;
        if (seed%47==2) frame=(-2147483647-1);
        U total=seed%29==0 ? 801 : seed%29==1 ? 800 : seed%29==2 ? 799 : r.Next()%330;
        if (!seed) total=0;
        add(total);
        failParticle=seed%11==3;
        failTrail=seed%13==5;
        if (seed&1) b.Upload(float(frame)+0.75f);
        draw(frame);
        blocked^=6;
        failParticle=seed%17==1;
        failTrail=seed%19==1;
        add(r.Next()%245);
        b.Prune(float(frame)+1.5f);
        b.State();
        draw(frame+int(frame<2147483647));
        if (seed&2) {
            b.Clear();
            b.State();
        }
        add(r.Next()%40);
        failParticle=failTrail=false;
        draw(5000);
    }
    if (drain) world.Restore();
    world.Verify();
}

template<class Batch,class World> int Run(int argc,char** argv) {
    Random r{0x4c1000};
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    World world;
    for (int i=0;i<n;++i) {
        Begin(i);
        Test<Batch>(world,i,r);
        std::puts("");
    }
    return 0;
}
} // namespace batchtest
