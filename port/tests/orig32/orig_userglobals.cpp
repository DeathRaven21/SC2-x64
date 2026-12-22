#include "classic_locale.h"
#include "bvser.h"
#include "../userglobals_fixture.h"

namespace userglobals {
using bvser32::Word;
struct Original {
    void Categories() {
        for (U i=0;i<5;++i) {
            Call(0x108d8f0+i*16);
            auto p=Word(0x18f0b04+i*4);
            if (p==0x1688114 && Word(p)==0x1331c7c) std::putchar('S');
            else if (p==0x168811c && Word(p)==0x1331ca8) std::putchar('G');
            else std::abort();
        }
        std::puts("");
    }
    U Initialize(U group,U index,U initial) {
        // Each object file contributed one full reset followed by four
        // low 24-bit masks, with uninitialized and initialized words split.
        struct Mapping { U entry,blank,data; };
        static constexpr Mapping groups[]{
            {0x1064980,0x18ccfec,0x1527d4c},
            {0x1064a40,0x18cd0e0,0x1527d64},
            {0x1064da0,0x18cd0f0,0x1527e3c},
            {0x1064e00,0x18cd100,0x1527e54},
            {0x106a6a0,0x18d35ac,0x15285ac},
            {0x107d8b0,0x18e2de8,0x15291e0},
            {0x1084a90,0x18e956c,0x15294c4},
            {0x108ae90,0x18ed64c,0x152a79c},
            {0x108b120,0x18ef2f4,0x152a830},
            {0x108cd20,0x18f0364,0x152ad20},
            {0x108ce50,0x18f04d4,0x152ad50},
            {0x108d0c0,0x18f068c,0x152ad84},
            {0x108d540,0x18f07e0,0x152ae60},
            {0x108d980,0x18f0b1c,0x152aed8},
            {0x108d9e0,0x18f0b2c,0x152aef0},
            {0x108dde0,0x18f0ed4,0x152af88},
            {0x108e600,0x18f1c60,0x152afe0},
            {0x108e6b0,0x18f1c84,0x152aff8},
            {0x108e9d0,0x18f1f54,0x152b160},
            {0x108eb10,0x18f2054,0x152b178},
            {0x108eb90,0x18f2348,0x152b190},
            {0x108ebf0,0x18f2358,0x152b1a8},
            {0x108ec50,0x18f2368,0x152b1c0},
            {0x108ecb0,0x18f2378,0x152b1d8},
            {0x1090480,0x18f32a8,0x152b7dc},
            {0x1090580,0x18f3338,0x152b7f4},
            {0x10909a0,0x18f3a6c,0x152b80c},
            {0x1090bd0,0x18f3d04,0x152b824},
            {0x1090d40,0x18f3d78,0x152b848},
            {0x1090ff0,0x18f4084,0x152b860},
            {0x1091130,0x18f41a0,0x152b878},
            {0x1091460,0x18f452c,0x152b890},
            {0x1091960,0x18f49c0,0x152b8bc},
            {0x1092040,0x18f5090,0x152b8d4},
            {0x1092c40,0x18f5a30,0x152b98c},
            {0x1092ef0,0x18f5cb4,0x152b9bc},
            {0x1093030,0x18f6014,0x152b9d4},
            {0x1093140,0x18f614c,0x152b9ec},
            {0x1093270,0x18f6450,0x152ba3c},
            {0x1093360,0x18f6a8c,0x152ba54},
            {0x1093450,0x18f6adc,0x152ba6c},
            {0x1093540,0x18f6b28,0x152ba84},
            {0x1093630,0x18f6be4,0x152ba9c},
            {0x1093720,0x18f6ce0,0x152bab4},
            {0x1093880,0x18f6dd8,0x152bacc},
            {0x10939c0,0x18f6ff0,0x152bae4},
            {0x1093b10,0x18f70fc,0x152bafc},
            {0x1093c00,0x18f71e0,0x152bb14},
            {0x1093e20,0x18f7338,0x152bb2c},
            {0x1093f60,0x18f73a0,0x152bb44},
            {0x10940c0,0x18f7430,0x152bb5c},
            {0x1094240,0x18f7530,0x152bb74},
            {0x1094d70,0x18f76e8,0x152bf00}
        };
        static_assert(sizeof(groups)/sizeof(*groups)==GroupCount);
        auto row=groups[group];
        U slot=index<2 ? row.blank+8*index : row.data+8*(index-2);
        U& value=Word(slot);
        const U original=value,adjacent=Word(slot+4);
        if (!seen[group][index]) {
            seen[group][index]=true;
            if (original!=initial) std::abort();
        }
        value=initial;
        Call(row.entry+(index?index+1:0)*16);
        if (Word(slot+4)!=adjacent) std::abort();
        U result=value;
        value=original;
        return result;
    }
    bool seen[GroupCount][5]{};
};
} // namespace userglobals

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    return userglobals::Run<userglobals::Original>(argc,argv);
}
