#include "child_plan.h"

namespace commandplan {
struct Guards {
    inline static constexpr Descriptor descriptions[]{
        {0x15608ac,0x4c,0x1384e78,0,0,0x8c6290,0x8c5b10,0x8c6390,0x8c63e0,
         0x8c61e0,0x8c61c0,0x8c6140,false,true},
        {0x1561f8c,0x4c,0x1385c80,0,0,0x8e0420,0x8dfcc0,0x8e0520,0x8e0570,
         0x8e0370,0x8e0350,0x8e02d0},
        {0x1562248,0x4c,0x1385dbc,0,0,0x8e3980,0x8e3220,0x8e3a80,0x8e3ad0,
         0x8e38d0,0x8e38b0,0x8e3830},
        {0x156207c,0x58,0x1385cec,0,0,0x8e18c0,0x8e0ad0,0x8e19c0,0x8e1a10,
         0x8e1810,0x8e17f0,0x8e1770,false,true}
    };
    inline static U baseType,base;
    inline static bool added;
    static void Start() {
        rootplan32::Register();
        if ((added=!Lookup(0x1551c98))) Call(0x1083ea0);
    }
    static void Register() {
        squad32::CheckHelper(0x18e6d44,0x8c5b10,0x8c5b30,0x8c5b50,0x8c6160,0x8c5b80,0x8c5bb0);
        squad32::CheckHelper(0x18e79dc,0x8dfcc0,0x8dfcd0,0x8dfcf0,0x8e02f0,0x8dfd20,0x8dfd50);
        squad32::CheckHelper(0x18e7aec,0x8e3220,0x8e3230,0x8e3250,0x8e3850,0x8e3280,0x8e32b0);
        squad32::CheckHelper(0x18e79f4,0x8e0ad0,0x8e0af0,0x8e0b10,0x8e1790,0x8e0b40,0x8e0b70);
        for (U fn:{0x1081de0,0x1081e00,0x1082930,0x1082950,0x10829a0,0x10829c0,
                   0x1082a80,0x1082aa0,0xb661b0}) Call(fn);
        baseType=Lookup(0x1551c98);
        U ref[2]{};
        Call(Word(baseType+0x48),{},{P(ref)});
        Require(ref[0] && ref[1]==baseType);
        base=ref[0];
        for (U offset=0x34;offset<=0x48;offset+=4) Word(base+offset)=0;
    }
    static void Finish() {
        Call(Word(baseType+0x50),{},{base});
        for (U fn:{0x10b5260,0x10b5200,0x10b5100,0x10b50a0,0x10b5050,0x10b4ff0,
                   0x10b4010,0x10b3fb0}) Call(fn);
    }
    template<class Archive> static void Bind(Archive& a,bool read) {
        cmdlist32::Bind(a,read,base,baseType);
    }
    template<class Slot,class Link>
    static void Fields(U p,Case d,bool read,Slot slot,Link link) {
        bool expansion=d.Kind()==3;
        link(expansion?0x4c:0x40,0);
        if (d.Kind()!=0 || !read || d.Version(2)>1)
            slot(expansion?0x54:0x48,d.i*17+1);
        if (expansion) {
            slot(0x40,d.Flag(5)?base:0);
            if (!read || d.Version(1)) {
                float radius=d.Scalar();
                U bits;
                std::memcpy(&bits,&radius,4);
                slot(0x44,bits);
                auto& flag=*reinterpret_cast<unsigned char*>(p+0x48);
                if (read) Require(flag==d.Flag(6));
                else flag=d.Flag(6);
            }
        }
    }
};
struct BaseBinding {
    static void Start() { Guards::Start(); }
    static void Finish() {
        if (Guards::added) Call(0x10b69c0);
        rootplan32::Finish();
    }
    template<class A> static void Bind(A& a,bool read) { Guards::Bind(a,read); }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using Test=commandplan::Original<commandplan::Guards,commandplan::BaseBinding>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):768,"guardplan32.tmp");
}