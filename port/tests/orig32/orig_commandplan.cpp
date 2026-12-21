#include "child_plan.h"

namespace commandplan {
struct Commander {
    inline static constexpr Descriptor descriptions[]{
        {0x1560c10,0xcc,0x13851d0,0x8c7950,0x8ca2d0,0x8ca2b0,0x8c79f0,0x8ca310,0x8ca5c0,
             0x8c9fd0,0x8c9f90,0},
        {0x1560c38,0x4c,0x138522c,0x8c9740,0x8ca3b0,0x8ca390,0x8c97e0,0x8ca3f0,0x8ca790,
             0x8c9ff0,0x8c9fb0,0x8c9eb0},
        {0x1562fac,0x44,0x1387e3c,0x90aa80,0x90b020,0x90b000,0x90ab20,0x90b060,0x90b230,
             0x90ae60,0x90ae40,0x90ad60}
    };
    static void Register() {
        squad32::CheckHelper(0x18e6ea4,0x8c7950,0x8ca2b0,0x8c78c0,0x8c9df0,0x8c78f0,0x8c7920);
        squad32::CheckHelper(0x18e6eb8,0x8c79f0,0x8c7a00,0x8c7a20,0x8c9e50,0x8c7a50,0x8c7a80);
        squad32::CheckHelper(0x18e6ecc,0x8c9740,0x8ca390,0x8c96b0,0x8c9ed0,0x8c96e0,0x8c9710);
        squad32::CheckHelper(0x18e6f44,0x8c97e0,0x8c97f0,0x8c9810,0x8c9f30,0x8c9840,0x8c9870);
        squad32::CheckHelper(0x18e862c,0x90aa80,0x90b000,0x90a9f0,0x90ad80,0x90aa20,0x90aa50);
        squad32::CheckHelper(0x18e8640,0x90ab20,0x90ab30,0x90ab50,0x90ade0,0x90ab80,0x90abb0);
        for (U fn:{0x1081ee0,0x1081f00,0x1081f40,0x1081f80,0x1081fa0,0x1081fe0,
                   0x1083a60,0x1083a80,0x1083ac0,0xb661b0}) Call(fn);
    }
    static void Finish() {
        for (U f:{0x10b6210,0x10b61e0,0x10b6180,0x10b4260,0x10b4230,0x10b41d0,
                  0x10b41a0,0x10b4170,0x10b4110}) Call(f);
    }
    template<class Slot,class Link>
    static void Fields(U p,Case d,bool read,Slot slot,Link link) {
        U bits;
        float scalar=d.Scalar();
        std::memcpy(&bits,&scalar,4);
        if (d.Kind()==2) slot(0x40,bits);
        else {
            link(0x40,0);
            if (!d.Kind()) {
                link(0x48,1);
                slot(0x50,bits);
                for (U i=0;i<4;++i) {
                    auto q=p+0x5c+i*28;
                    if (read) Require(squad32::Text(q)==d.Id(i));
                    else squad32::Text(q,d.Id(i));
                }
            }
            for (U i=0;i<(d.Kind()?1u:5u);++i) {
                auto& b=*reinterpret_cast<unsigned char*>(p+(d.Kind()?0x48:0x54)+i);
                if (read) Require(b==d.Flag(i)); else b=d.Flag(i);
            }
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<commandplan::Original<commandplan::Commander>>(argc>1 ? std::atoi(argv[1]):512,"commandplan32.tmp");
}
