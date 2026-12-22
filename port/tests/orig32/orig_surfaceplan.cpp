#include "child_plan.h"
#include "../airplan_fixture.h"

namespace commandplan {
struct Surface {
    inline static constexpr Descriptor descriptions[]{
        {0x1561cd4,0x54,0x1385ac8,0,0,0x8dc900,0x8db680,0x8dcee0,0x8dd0e0,
         0x8dc830,0x8dc6a0,0x8dc4c0},
        {0x1561cf8,0x54,0x1385b14,0,0,0x8dcd70,0x8dbfd0,0x8dcf60,0x8dd100,
         0x8dc850,0x8dc810,0x8dc610},
        {0x1561eac,0x94,0x1385c18,0,0,0x8df3f0,0x8de760,0x8df4e0,0x8df530,
         0x8df350,0x8df330,0x8df2b0},
        {0x1562160,0x78,0x1385d54,0,0,0x8e2a60,0x8e2030,0x8e2b50,0x8e2ba0,
         0x8e29c0,0x8e29a0,0x8e2920}
    };
    static void Register() {
        Call(0x1068a30);
        Call(0x107f290);
        squad32::CheckHelper(0x18e778c,0x8db680,0x8db690,0x8db6b0,0x8dc4e0,0x8db6e0,0x8db710);
        squad32::CheckHelper(0x18e7804,0x8dbfd0,0x8dbfe0,0x8dc000,0x8dc630,0x8dc030,0x8dc060);
        squad32::CheckHelper(0x18e78fc,0x8de760,0x8de770,0x8de790,0x8df2d0,0x8de7c0,0x8de7f0);
        squad32::CheckHelper(0x18e7ad4,0x8e2030,0x8e2040,0x8e2060,0x8e2940,0x8e2090,0x8e20c0);
        for (U fn:{0x1082780,0x10827a0,0x10827e0,0x1082800,0x10828c0,0x10828e0,0x1082a10,0x1082a30,
                   0xb661b0}) Call(fn);
    }
    static void Finish() {
        for (U fn:{0x10b51b0,0x10b5150,0x10b4fa0,0x10b4f40,0x10b4e40,0x10b4de0,0x10b4db0,0x10b4d50}) Call(fn);
        for (U fn:{0x10b12f0,0x109ea20,0x109ea50}) Call(fn);
    }
    template<class SlotFn,class Link>
    static void Fields(U p,Case d,bool read,SlotFn slot,Link link) {
        auto number=[&](U offset,U k) {
            float value=Number(d,k);
            U bits;
            std::memcpy(&bits,&value,4);
            slot(offset,bits);
        };
        auto flag=[&](U offset) {
            auto& moving=*reinterpret_cast<unsigned char*>(p+offset);
            if (read) Require(moving==d.Flag(5));
            else moving=d.Flag(5);
        };
        if (d.Kind()<2) {
            flag(0x40);
            for (U i=0;i<4;++i) number(0x44+4*i,i);
            return;
        }
        for (U i=0;i<6;++i) number(0x40+4*i,i);
        auto vector=[&](U offset,U descriptor,U size,U count) {
            U type=Lookup(descriptor);
            U idx=Call(Slot(type,6),{0,type});
            if (!read) Call(Slot(idx,2),{0,idx},{p+offset,count});
            U begin=Word(p+offset+4);
            Require(Word(p+offset+8)==begin+size*count);
            return begin;
        };
        auto names=Names(d);
        U first=vector(0x58,0x1535450,28,U(names.size()));
        for (U i=0;i<names.size();++i) {
            if (read) Require(squad32::Text(first+28*i)==names[i]);
            else squad32::Text(first+28*i,names[i]);
        }
        if (d.Kind()==2) {
            U count=d.i/4%11;
            U route=vector(0x68,0x155bdd0,12,count);
            for (U i=0;i<count*3;++i) {
                float value=Number(d,i+10);
                if (read) Require(!std::memcmp(reinterpret_cast<void*>(route+4*i),&value,4));
                else std::memcpy(reinterpret_cast<void*>(route+4*i),&value,4);
            }
            flag(0x78);
            number(0x7c,6);
            link(0x80,0);
            for (U i=0;i<3;++i) number(0x88+4*i,i+7);
        } else {
            flag(0x68);
            for (U i=0;i<3;++i) number(0x6c+4*i,i+6);
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using Test=commandplan::Original<commandplan::Surface>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):1024,"surfaceplan32.tmp");
}
