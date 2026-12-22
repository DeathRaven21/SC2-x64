#include "child_plan.h"
#include "unit_weapon.h"

namespace commandplan {
struct Weapons {
    inline static weaponunit32::Weapon weapon;
    static void Start() {
        rootplan32::Register();
        if (!Lookup(0x1545264)) weaponunit32::Register();
        Call(0x1077f80);
        Call(0xb661b0);
        Require(Lookup(0x1549ddc) && Lookup(0x1546cf8));
    }
    static void Finish() {
        Require(!Word(weapon.Obj()+0x14));
        Call(0x10ac6f0);
        Call(0x10ac630);
        rootplan32::Finish();
    }
    template<class A> static void Bind(A& a,bool read) {
        cmdlist32::Bind(a,read,weapon.Obj(),Lookup(0x1545264));
    }
};
struct Silos {
    inline static constexpr Descriptor descriptions[]{
        {0x15625e0,0x78,0x138781c,0,0,0x8fd3f0,0x8fc7d0,0x8fd510,0x8fd560,
         0x8fd320,0x8fd300,0x8fd280,false,true},
        {0x15626a0,0x50,0x13878c0,0,0,0x8fec50,0x8fdb00,0x8fed40,0x8fed90,
         0x8feba0,0x8feb80,0x8feb00,false,true},
        {0x156277c,0x58,0x1387938,0,0,0x8ffd30,0x8ff330,0x8ffe50,0x8ffea0,
         0x8ffc60,0x8ffc40,0x8ffbc0}
    };
    static void Register() {
        squad32::CheckHelper(0x18e804c,0x8fc7d0,0x8fc7f0,0x8fc810,0x8fd2a0,0x8fc840,0x8fc870);
        squad32::CheckHelper(0x18e80cc,0x8fdb00,0x8fdb20,0x8fdb40,0x8feb20,0x8fdb70,0x8fdba0);
        squad32::CheckHelper(0x18e814c,0x8ff330,0x8ff340,0x8ff360,0x8ffbe0,0x8ff390,0x8ff3c0);
        for (U fn:{0x1083500,0x1083520,0x1083590,0x10835b0,0x1083620,0x1083640,0xb661b0}) Call(fn);
    }
    static void Finish() {
        for (U fn:{0x10b5c30,0x10b5bd0,0x10b5b80,0x10b5b20,0x10b5ad0,0x10b5a70}) Call(fn);
    }
    template<class SlotFn,class Link>
    static void Fields(U p,Case d,bool read,SlotFn slot,Link link) {
        auto number=[&](U offset,float value) {
            U bits;
            std::memcpy(&bits,&value,4);
            slot(offset,bits);
        };
        number(0x40,d.Scalar());
        if (d.Kind()==0) {
            link(0x44,0);
            U first=Word(p+0x58),weak=Word(p+0x44);
            bool cargo=weak && d.Flag(5);
            if (!read && cargo) {
                Word(first)=weak+4;
                Word(p+0x5c)=first+4;
            } else if (read) {
                if (cargo && d.Version(1))
                    Require(Word(p+0x5c)==first+4 && Word(first)==weak+4);
                else Require(Word(p+0x5c)==first);
            }
        } else if (d.Kind()==1) {
            if (!read || d.Version(2)>1) number(0x44,d.Scalar()+33.75f);
            slot(0x48,d.i%8);
            slot(0x4c,d.i%37+8);
        } else {
            number(0x44,d.Scalar()+17.f);
            link(0x48,0);
            U w=d.Flag(6)?Weapons::weapon.Obj():0;
            if (read) Require(Word(p+0x50)==(w?w+0x14:0));
            else Call(0x75aed0,{p+0x50,w});
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using Test=commandplan::Original<commandplan::Silos,commandplan::Weapons>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):1152,"siloplan32.tmp");
}
