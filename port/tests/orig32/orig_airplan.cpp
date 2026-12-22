#include "child_plan.h"
#include "../airplan_fixture.h"

namespace commandplan {
struct AirPlans {
    inline static constexpr Descriptor descriptions[]{
        {0x15607ac,0x88,0x1384e04,0,0,0x8c5160,0x8c4580,0x8c5250,0x8c52c0,
         0x8c50c0,0x8c50a0,0x8c5020},
        {0x156098c,0x70,0x1384ee0,0,0,0x8c7040,0x8c69b0,0x8c7160,0x8c71b0,
         0x8c6f70,0x8c6f50,0x8c6ed0,true}
    };
    static void Register() {
        squad32::CheckHelper(0x18e6d2c,0x8c4580,0x8c4590,0x8c45b0,0x8c5040,0x8c45e0,0x8c4610);
        squad32::CheckHelper(0x18e6dc4,0x8c69b0,0x8c69c0,0x8c69d0,0x8c6ef0,0x8c6a00,0x8c6a30);
        for (U fn:{0x1068a30,0x1081d70,0x1081d90,0x1081e50,0x1081e70,0xb661b0}) Call(fn);
        Require(Lookup(0x1535450) && Lookup(0x152e0f8) && Lookup(0x153fe38));
    }
    static void Finish() {
        for (U fn:{0x10b40c0,0x10b4060,0x10b3f60,0x10b3f00,0x109ea20,0x109ea50}) Call(fn);
    }
    template<class SlotFn,class Link>
    static void Fields(U p,Case d,bool read,SlotFn slot,Link link) {
        link(0x40,0);
        if (d.Kind()) return;
        auto scalar=[&](U offset,U k) {
            float value=Number(d,k);
            U bits;
            std::memcpy(&bits,&value,4);
            slot(offset,bits);
        };
        for (U i=0;i<6;++i) scalar(0x48+4*i,i);
        auto names=Names(d);
        U type=Lookup(0x1535450);
        U idx=Call(Slot(type,6),{0,type});
        if (!read) Call(Slot(idx,2),{0,idx},{p+0x60,U(names.size())});
        U begin=Word(p+0x64);
        Require(Word(p+0x68)==begin+28*names.size());
        for (U i=0;i<names.size();++i) {
            if (read) Require(squad32::Text(begin+28*i)==names[i]);
            else squad32::Text(begin+28*i,names[i]);
        }
        auto& moving=*reinterpret_cast<unsigned char*>(p+0x70);
        if (read) Require(moving==d.Flag(5));
        else moving=d.Flag(5);
        for (U i=0;i<5;++i) scalar(0x74+4*i,i+6);
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using Test=commandplan::Original<commandplan::AirPlans>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):768,"airplan32.tmp");
}
