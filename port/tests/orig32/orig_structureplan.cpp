#include "child_plan.h"
#include "unit_weapon.h"

namespace commandplan {
struct WeaponBinding {
    inline static weaponunit32::Weapon weapon;
    static void Start() {
        rootplan32::Register();
        if (!Lookup(0x1545264)) weaponunit32::Register();
        Require(Lookup(0x1545264) && Lookup(0x15419e0));
    }
    static void Finish() { rootplan32::Finish(); }
    template<class A> static void Bind(A& a,bool read) {
        cmdlist32::Bind(a,read,weapon.Obj(),Lookup(0x1545264));
    }
};

struct Structures {
    inline static constexpr Descriptor descriptions[]{
        {0x1561a00,0x54,0x13857a4,0,0,0x8d82b0,0x8d3700,0x8d8f80,0x8d9600,
         0x8d80e0,0x8d7fa0,0x8d7aa0},
        {0x1561a28,0x50,0x13857f0,0,0,0x8d8400,0x8d3e00,0x8d9000,0x8d9620,
         0x8d8100,0x8d7fc0,0x8d7b20},
        {0x1561a50,0x50,0x138583c,0,0,0x8d8570,0x8d42e0,0x8d9080,0x8d9640,
         0x8d8120,0x8d7fe0,0x8d7ba0},
        {0x1561a74,0x4c,0x1385888,0,0,0x8d86c0,0x8d47a0,0x8d9100,0x8d9660,
         0x8d8140,0x8d8000,0x8d7c20,false,false,0,true},
        {0x1561aec,0x4c,0x138596c,0,0,0x8d8af0,0x8d6230,0x8d9280,0x8d96c0,
         0x8d81a0,0x8d8060,0x8d7da0},
        {0x1561b18,0x48,0x13859b8,0,0,0x8d8c20,0x8d6970,0x8d9300,0x8d96e0,
         0x8d81c0,0x8d8080,0x8d7e20,true},
        {0x1561b40,0x48,0x1385a04,0,0,0x8d8d50,0x8d7080,0x8d9380,0x8d9700,
         0x8d81e0,0x8d80a0,0x8d7ea0,true},
        {0x1561b64,0x48,0x1385a50,0,0,0x8d8e80,0x8d7650,0x8d9400,0x8d9720,
         0x8d8200,0x8d80c0,0x8d7f20,true},
        {0x1561dd0,0x48,0x1385b8c,0,0,0x8de000,0x8ddb20,0x8de100,0x8de150,
         0x8ddf50,0x8ddf30,0x8ddeb0,true}
    };
    static void Register() {
        squad32::CheckHelper(0x18e733c,0x8d3700,0x8d3710,0x8d3730,0x8d7ac0,0x8d3760,0x8d3790);
        squad32::CheckHelper(0x18e73b4,0x8d3e00,0x8d3e10,0x8d3e30,0x8d7b40,0x8d3e60,0x8d3e90);
        squad32::CheckHelper(0x18e742c,0x8d42e0,0x8d42f0,0x8d4310,0x8d7bc0,0x8d4340,0x8d4370);
        squad32::CheckHelper(0x18e74a4,0x8d47a0,0x8d47b0,0x8d47c0,0x8d7c40,0x8d47f0,0x8d4820);
        squad32::CheckHelper(0x18e760c,0x8d6230,0x8d6240,0x8d6260,0x8d7dc0,0x8d6290,0x8d62c0);
        squad32::CheckHelper(0x18e7684,0x8d6970,0x8d6980,0x8d6990,0x8d7e40,0x8d69c0,0x8d69f0);
        squad32::CheckHelper(0x18e76fc,0x8d7080,0x8d7090,0x8d70a0,0x8d7ec0,0x8d70d0,0x8d7100);
        squad32::CheckHelper(0x18e7774,0x8d7650,0x8d7660,0x8d7670,0x8d7f40,0x8d76a0,0x8d76d0);
        squad32::CheckHelper(0x18e78e4,0x8ddb20,0x8ddb30,0x8ddb40,0x8dded0,0x8ddb70,0x8ddba0);
        for (U fn:{0x1082390,0x10823b0,0x10823f0,0x1082410,0x1082450,0x1082470,0x10824b0,0x10824d0,
                   0x10825d0,0x10825f0,0x1082630,0x1082650,0x1082690,0x10826b0,0x10826f0,0x1082710,
                   0x1082850,0x1082870,0xb661b0}) Call(fn);
    }
    static void Finish() {
        for (U fn:{0x10b4ef0,0x10b4e90,0x10b4d00,0x10b4ca0,0x10b4c70,0x10b4c10,0x10b4be0,0x10b4b80,
                   0x10b4b50,0x10b4af0,0x10b49a0,0x10b4940,0x10b4910,0x10b48b0,0x10b4880,0x10b4820,
                   0x10b47f0,0x10b4790}) Call(fn);
    }
    template<class SlotFn,class Link>
    static void Fields(U p,Case d,bool read,SlotFn slot,Link link) {
        (void)p;
        (void)read;
        auto number=[&](U offset,float f) {
            U bits;
            std::memcpy(&bits,&f,4);
            slot(offset,bits);
        };
        if (d.Kind()<3) {
            number(0x40,d.Scalar());
            number(0x44,-33.5f);
            number(0x48,d.Scalar()+10.f);
            number(0x4c,d.Scalar()-9.25f);
            if (!d.Kind()) slot(0x50,1+(d.i/9)%5);
        } else {
            link(0x40,0);
            if (d.Kind()==3) slot(0x48,d.Flag(6)?WeaponBinding::weapon.Obj():0);
            if (d.Kind()==4) number(0x48,d.Scalar());
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using Test=commandplan::Original<commandplan::Structures,commandplan::WeaponBinding>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):1728,"structureplan32.tmp");
}
