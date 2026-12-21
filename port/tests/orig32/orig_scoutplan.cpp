#include "child_plan.h"

namespace commandplan {
struct Scouts {
    inline static constexpr Descriptor descriptions[]{
        {0x1560e84,0x8c,0x13853e8,0x8cbdb0,0x8cd9b0,0x8cd990,0x8cbe70,0x8cd9f0,0x8cdbc0,
         0x8cd7b0,0x8cd790,0x8cd6b0},
        {0x1561a9c,0x4c,0x13858d4,0,0,0x8d8810,0x8d4e50,0x8d9180,0x8d9680,
         0x8d8160,0x8d8020,0x8d7ca0,true},
        {0x1561ac4,0x58,0x1385920,0,0,0x8d8990,0x8d5710,0x8d9200,0x8d96a0,
         0x8d8180,0x8d8040,0x8d7d20}
    };
    static void Register() {
        squad32::CheckHelper(0x18e703c,0x8cbdb0,0x8cd990,0x8cbd20,0x8cd6d0,0x8cbd50,0x8cbd80);
        squad32::CheckHelper(0x18e7050,0x8cbe70,0x8cbe80,0x8cbea0,0x8cd730,0x8cbed0,0x8cbf00);
        squad32::CheckHelper(0x18e751c,0x8d4e50,0x8d4e60,0x8d4e70,0x8d7cc0,0x8d4ea0,0x8d4ed0);
        squad32::CheckHelper(0x18e7594,0x8d5710,0x8d5720,0x8d5740,0x8d7d40,0x8d5770,0x8d57a0);
        for (U fn:{0x10820a0,0x10820c0,0x1082100,0x1082510,0x1082530,0x1082570,0x1082590,0xb661b0}) Call(fn);
        Require(Lookup(0x152e0f8));
        const U blank[]{0x8cba70,0x8d4c10,0x8d5460};
        for (U k=0;k<3;++k) {
            auto& desc=descriptions[k];
            U data[35]{};
            Require(Call(blank[k],{0,0,0,0,P(data)})==P(data));
            Require(data[0]==desc.vft && !data[3] && !data[4]);
            Call(Word(Lookup(desc.descriptor)+0x5c),{},{P(data)});
        }
    }
    static void Finish() {
        for (U fn:{0x10b4ac0,0x10b4a60,0x10b4a30,0x10b49d0,0x10b43f0,0x10b43c0,0x10b4360}) Call(fn);
    }
    template<class Slot,class Link>
    static void Fields(U p,Case d,bool read,Slot slot,Link link) {
        auto scalar=[&](U offset,float f) {
            U bits;
            std::memcpy(&bits,&f,4);
            slot(offset,bits);
        };
        auto point=[&](U offset,U i) {
            scalar(offset,d.Scalar()+i);
            scalar(offset+4,-d.Scalar()+i*.25f);
            scalar(offset+8,d.Scalar()*2-i);
        };
        if (!d.Kind()) {
            link(0x40,0);
            point(0x48,1);
            point(0x54,2);
            point(0x60,3);
            if (read) Require(squad32::Text(p+0x6c)==d.Id(0));
            else squad32::Text(p+0x6c,d.Id(0));
            slot(0x88,d.i%13-5);
        } else if (d.Kind()==2) {
            link(0x40,1);
            point(0x48,2);
            scalar(0x54,d.Scalar());
        } else point(0x40,1);
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<commandplan::Original<commandplan::Scouts>>(argc>1 ? std::atoi(argv[1]):512,"scoutplan32.tmp");
}
