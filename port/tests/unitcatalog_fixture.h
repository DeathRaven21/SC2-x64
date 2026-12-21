#pragma once
#include "unitbp_fixture.h"

// Test one shared weapon index. Units from overlapping base, DLC and
// campaign paths are queried independently so no load-order map is implied.
namespace unitcatalog {
using bptest::Check;
using bptest::Environment;
using unitbp::U;
using bpdata::U32;

template<class Driver> int Run(int argc,char** argv) {
    const bool binary=bptest::InputMode(argc,argv);
    if (binary) {
        Driver d;
        std::string name,kind;
        Check(d.env.Next(name,kind) && kind=="SpecFootprints");
        d.Footprints();
        bool linked=false;
        while (d.env.Next(name,kind)) {
            if (kind=="WeaponBlueprint" && !linked) d.AddWeapon(name);
            else {
                Check(kind=="UnitBlueprint");
                if (!linked) { d.Link(); linked=true; }
                unitbp::PrepareTree(d.env);
                bptest::Print(d.Unit(name),true);
            }
        }
        Check(linked);
        return 0;
    }
    int n=argc>1 ? std::atoi(argv[1]) : 128;
    for (int i=0;i<n;++i) {
        Driver d;
        d.env.Synthetic(R"({{Name="land",SizeX=3,SizeZ=4,OccupancyCaps=1},
                         {Name="water",SizeX=3,SizeZ=4,OccupancyCaps=8}})");
        d.Footprints();
        d.env.Synthetic(R"({Label="beam",TurretBonePitch="Barrel2",RateOfFire=1.5})");
        d.AddWeapon("weapons/beam");
        if (i%2) d.env.Synthetic(R"({Label="cannon",ProjectilesPerOnFire=0.1})");
        else d.env.Synthetic(R"({Label="cannon",ProjectilesPerOnFire=2})");
        d.AddWeapon("weapons/cannon");
        Check(d.converted.at(0) && d.converted.at(1)==!(i%2));
        d.Link();
        for (int j=0;j<3;++j) {
            std::string s=R"({SizeX=2,SizeZ=5,Weapons={"WEAPONS/Beam","missing","weapons\cannon","weapons/beam"},
                               Physics={MaxSpeed=8,MotionType="RULEUMT_)";
            s+=(i+j)%2 ? "Land" : "Water";
            s+=R"("},Footprint={SizeX=)" +std::to_string(1+i%12)+"}}";
            d.env.Synthetic(s);
            bptest::Print(d.Unit("unit"+std::to_string(j)),false);
        }
    }
    return 0;
}
} // namespace unitcatalog
