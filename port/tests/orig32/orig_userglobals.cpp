#include "classic_locale.h"
#include "bvser.h"
#include "../userglobals_fixture.h"

namespace userglobals {
using bvser32::Word;
struct Original {
    void Categories() {
        struct Plane { U entry,base; };
        constexpr Plane copies[]{
            {0x108d8f0,0x18f0b04},
            {0x108e5b0,0x18f1c48},
            {0x108e660,0x18f1c6c},
            {0x108edc0,0x18f23f8},
            {0x1090da0,0x18f3d84},
            {0x1090fa0,0x18f4064},
            {0x1091360,0x18f4438},
            {0x1091ff0,0x18f5070},
            {0x1092bf0,0x18f5a10},
            {0x1092ea0,0x18f5c94},
            {0x1092fe0,0x18f5ff4},
            {0x1093830,0x18f6db8},
            {0x1093970,0x18f6fd0},
            {0x1093ac0,0x18f70dc},
            {0x1093dd0,0x18f7308},
            {0x1093f10,0x18f7370},
            {0x10941f0,0x18f7510},
        };
        static_assert(sizeof(copies)/sizeof(*copies)==CategoryCount);
        for (auto pair:copies) {
            for (U i=0;i<5;++i) {
                Call(pair.entry+i*16);
                auto p=Word(pair.base+i*4);
                if (p==0x1688114 && Word(p)==0x1331c7c) std::putchar('S');
                else if (p==0x168811c && Word(p)==0x1331ca8) std::putchar('G');
                else std::abort();
            }
            std::puts("");
        }
    }
    U Sign(U group,U seed) {
        struct Constants { U entry,source,negative,nan; bool signFirst; };
        constexpr Constants slots[]{
            {0x108ef40,0x18f2620,0x18f262c,0x18f2638,false},
            {0x108f120,0x18f2830,0x18f2834,0x18f2838,false},
            {0x108f200,0x18f2848,0x18f284c,0x18f2850,false},
            {0x108f260,0x18f285c,0x18f2860,0x18f2864,false},
            {0x108f2d0,0x18f2868,0x18f286c,0x18f2870,false},
            {0x108f330,0x18f2874,0x18f2878,0x18f287c,false},
            {0x108f390,0x18f2880,0x18f2884,0x18f2888,false},
            {0x108f3f0,0x18f288c,0x18f2890,0x18f2894,false},
            {0x108f450,0x18f2898,0x18f289c,0x18f28a4,false},
            {0x108f4c0,0x18f28a8,0x18f28ac,0x18f28b0,false},
            {0x108f520,0x18f28b4,0x18f28b8,0x18f28bc,false},
            {0x108f580,0x18f28c0,0x18f28c4,0x18f28c8,false},
            {0x108f5e0,0x18f28cc,0x18f28d0,0x18f28d4,false},
            {0x108f640,0x18f28d8,0x18f28dc,0x18f28e0,false},
            {0x108f6a0,0x18f28e4,0x18f28e8,0x18f28ec,false},
            {0x108f700,0x18f28f4,0x18f28f8,0x18f28fc,false},
            {0x108f9e0,0x18f2940,0x18f2944,0x18f2948,false},
            {0x108fa40,0x18f294c,0x18f2950,0x18f2954,false},
            {0x108fce0,0x18f30d4,0x18f313c,0x18f31a4,false},
            {0x108fe00,0x18f31bc,0x18f31c0,0x18f31c4,false},
            {0x108fe60,0x18f31c8,0x18f31cc,0x18f31d0,false},
            {0x108fec0,0x18f31d4,0x18f31d8,0x18f31dc,false},
            {0x108ff20,0x18f31e0,0x18f31e4,0x18f31e8,false},
            {0x108ff80,0x18f31ec,0x18f31f0,0x18f31f4,false},
            {0x108fff0,0x18f31fc,0x18f3200,0x18f3204,false},
            {0x10900b0,0x18f3210,0x18f3214,0x18f3218,false},
            {0x1090110,0x18f3228,0x18f322c,0x18f3230,false},
            {0x10903e0,0x18f3274,0x18f3278,0x18f327c,false},
            {0x1090520,0x18f32a0,0x18f329c,0x18f328c,true},
            {0x1090670,0x18f3330,0x18f332c,0x18f331c,true},
            {0x1090750,0x18f33cc,0x18f33c8,0x18f33b8,true},
            {0x10908a0,0x18f37e4,0x18f37e0,0x18f37d0,true},
            {0x1090940,0x18f3a04,0x18f3a00,0x18f39f0,true},
            {0x1090b70,0x18f3a64,0x18f3a60,0x18f3a50,true},
            {0x1090c60,0x18f3cfc,0x18f3cf8,0x18f3ce8,true},
            {0x1090ce0,0x18f3d54,0x18f3d50,0x18f3d40,true},
            {0x1090e20,0x18f3d70,0x18f3d6c,0x18f3d5c,true},
            {0x1090eb0,0x18f3e08,0x18f3e04,0x18f3df4,true},
            {0x1090f40,0x18f3f40,0x18f3f3c,0x18f3f2c,true},
            {0x10910d0,0x18f407c,0x18f4078,0x18f4054,true},
            {0x10911c0,0x18f4198,0x18f4194,0x18f4184,true},
            {0x1091300,0x18f420c,0x18f4208,0x18f41f8,true},
            {0x1091400,0x18f4434,0x18f4430,0x18f4420,true},
            {0x10914e0,0x18f4524,0x18f4520,0x18f4510,true},
            {0x10915f0,0x18f4550,0x18f454c,0x18f453c,true},
            {0x1091900,0x18f47a0,0x18f479c,0x18f478c,true},
            {0x1091a10,0x18f49b8,0x18f49b4,0x18f49a4,true},
            {0x1091f00,0x18f4e0c,0x18f4e08,0x18f4df8,true},
            {0x1091f90,0x18f4f70,0x18f4f6c,0x18f4f5c,true},
            {0x10920d0,0x18f5088,0x18f5084,0x18f5060,true},
            {0x1092b90,0x18f5370,0x18f536c,0x18f535c,true},
            {0x1092f80,0x18f5cac,0x18f5ca8,0x18f5c84,true},
            {0x10930e0,0x18f600c,0x18f6008,0x18f5fe4,true},
            {0x1093210,0x18f6144,0x18f6140,0x18f6130,true},
            {0x1093300,0x18f6448,0x18f6444,0x18f6434,true},
            {0x10933f0,0x18f6a84,0x18f6a80,0x18f6a70,true},
            {0x10934e0,0x18f6ad4,0x18f6ad0,0x18f6ac0,true},
            {0x10935d0,0x18f6b20,0x18f6b1c,0x18f6b0c,true},
            {0x10936c0,0x18f6bdc,0x18f6bd8,0x18f6bc8,true},
            {0x10937d0,0x18f6cd8,0x18f6cd4,0x18f6cc4,true},
            {0x1093910,0x18f6dd0,0x18f6dcc,0x18f6da8,true},
            {0x1093a60,0x18f6fe8,0x18f6fe4,0x18f6fc0,true},
            {0x1093ba0,0x18f70f4,0x18f70f0,0x18f70cc,true},
            {0x1093cb0,0x18f71d8,0x18f71d4,0x18f71d0,true},
            {0x1093d70,0x18f7270,0x18f726c,0x18f725c,true},
            {0x1093eb0,0x18f7330,0x18f732c,0x18f7328,true},
            {0x1093ff0,0x18f7398,0x18f7394,0x18f7390,true},
            {0x1094060,0x18f7404,0x18f7408,0x18f7410,false},
            {0x1094130,0x18f7428,0x18f7424,0x18f7414,true},
            {0x1094d10,0x18f7528,0x18f7524,0x18f7500,true},
        };
        static_assert(sizeof(slots)/sizeof(*slots)==FloatCount);
        auto row=slots[group];
        const U source=Word(row.source),negative=Word(row.negative),nan=Word(row.nan);
        // Always run the sign copy on the supplied bits before rebuilding
        // each group's constants, independent of its startup address order.
        Word(row.source)=seed;
        Call(row.entry+(row.signFirst?0:32));
        auto result=Word(row.negative);
        Call(row.entry+(row.signFirst?32:0));
        Call(row.entry+(row.signFirst?0:32));
        Call(row.entry+64);
        if (Word(row.source)!=0x7f800000 || Word(row.negative)!=0xff800000 ||
            Word(row.nan)!=0x7fc00000) std::abort();
        Word(row.source)=source;
        Word(row.negative)=negative;
        Word(row.nan)=nan;
        return result;
    }
    void ExtraNaNs() {
        struct Copy { U entry,target; };
        constexpr Copy singles[]{
            {0x108f1e0,0x18f2844},
            {0x1091c40,0x18f4ccc},
            {0x10941d0,0x18f7440},
        };
        for (auto pair:singles) {
            const U initial=Word(pair.target);
            Call(pair.entry);
            if (Word(pair.target)!=0x7fc00000) std::abort();
            Word(pair.target)=initial;
        }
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
