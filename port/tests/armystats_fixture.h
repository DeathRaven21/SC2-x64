#pragma once
#include "statstree_fixture.h"

namespace armytest {
using U=uint32_t;
constexpr unsigned entries=47;
struct Values {
    int type,mode;
    U bits;
};

template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])) : 4096;
    Driver tree;
    floats::Random rng{0x64fd20};
    for (U i=0;i<n;++i) {
        auto path=i%3 ? Path(rng) : std::string("Army_Sub_")+std::to_string(rng.Next()%37);
        auto name=path.c_str();
        U op=rng.Next()%12;
        int value=int(rng.Next());
        float delta=i%8 ? rng.Value() : -0.f;
        if (i%37==0) delta=floats::FromBits(0x7fc01002);
        auto* before=tree.Raw(name);
        auto* item=tree.Apply(name,op,value,delta);
        if (before) Check(item==before);
        if (!item) {
            Check(op==4);
            std::puts("miss");
            continue;
        }
        Check(item==tree.Raw(name));
        auto v=tree.Read(item);
        std::printf("%d %d %08x ",v.type,v.mode,v.bits);
        tree.Mode(item,1);
        auto* found=tree.Apply(name,4,0,0);
        Check(found==item);
        std::printf("%d ",tree.Read(item).mode);
        if (i%67==0) tree.ByBlueprint(item,i);
        std::puts("");
    }
    tree.Print(tree.Root());
    tree.Validate();
    return 0;
}
} // namespace armytest
