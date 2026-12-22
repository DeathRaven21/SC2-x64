#pragma once
#include "groundmesh_fixture.h"

namespace groundmesh {
struct Key { U order,diffuse,normal; };
struct Trace {
    U digest=2166136261u;
    void Show(U value) { digest=(digest^value)*16777619u; }
    void ShowKey(const Key& k) { Show(k.order);Show(k.diffuse);Show(k.normal); }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<n;++trial) {
        Driver d;
        floats::Random rng{0x9d1730+trial*19};
        U serial=0;
        for (U i=0;i<40;++i) {
            U j=trial%3==0?i:trial%3==1?39-i:rng.Next()%29;
            Key key{(j/9)*0x40000000u,((j/3)%3)*0x7fffffffu,j%3?j%3:~0u};
            d.Compare(key,{j%5,rng.Next(),rng.Next()});
            d.Add(key,serial++);
            d.Lookup(key);
            if (!(i%5)) d.Add(key,serial++);
            if (!(i%3)) d.Lookup({rng.Next(),rng.Next(),rng.Next()});
        }
        d.Snapshot();
        for (U i=0;i<12;++i) {
            U at=rng.Next()%d.Size();
            d.Erase(at,at+1);
            d.Snapshot();
        }
        U left=d.Size()/3;
        d.Erase(left,d.Size()-left);
        d.Snapshot();
        d.Erase(0,0);
        d.Erase(0,d.Size());
        d.Snapshot();
        d.Add({42,31,0},serial++);
        d.Snapshot();
        d.Finish();
        std::printf("%u %08x\n",trial,d.digest);
    }
    Driver::Limits();
    return 0;
}
} // namespace groundmesh
