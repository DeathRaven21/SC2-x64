#pragma once
#include "animbp_fixture.h"
#include <fcntl.h>
#include <io.h>

namespace weaponbp {
using animtest::Check;
using animtest::U;

// A stand-in for the rules catalog. Include the original text in the trace
// and return category sets which exercise both inline and heap storage.
template<class Add> void Category(const char* name,Add add) {
    std::printf(" %s;",name);
    U code=0;
    for (;*name;++name) code=code*33+static_cast<unsigned char>(*name);
    add(code%63);
    if (code&4) add(160+code%32);
}

inline std::string Input(int i) {
    if (i%11==0) return "input={}";
    const char* arcs[]={"RULEUBA_LowArc","RULEUBA_HighArc","RULEUBA_None"};
    const char* targets[]={"RULEWTT_Projectile","RULEWTT_Unit","RULEWTT_Prop"};
    const char* ranges[]={"UWRC_DirectFire","UWRC_AntiNavy","UWRC_AntiAir","UWRC_Maximum","UWRC_IndirectFire"};
    std::string s="input={";
    s+="Label='synth"+std::to_string(i)+"',ProjectileId='/PROJECTILES\\\\Sample',TargetType='"+targets[i%3]+
        "',BallisticArc='"+arcs[(i+1)%3]+"',RangeCategory='"+ranges[i%5]+"',TargetPathType='Air',";
    s+="MuzzleVelocity=350.5,TargetPriorities={'AIR','LAND','ALLUNITS + STRUCTURE'},";
    s+="Ammo={MaxStorage=27,InitialStored=-1,EnergyCost=100.25},TrackingRadius=0.5,Damage=32,";
    if (i%3==0) s+="FireTargetLayerCaps={Air='Land|Sub',Land='bad',Seabed='127',Sub='Water',Water='LAND'},";
    else if (i%3==1) s+="FireTargetLayerCaps={Air='LAYER_Land|Water',Land='Water|Seabed|Air',Sub='2'},";
    else s+="FireTargetLayerCaps={Air='',Land='None',Sub='',Water='16|1'},";
    if (i%4==0) s+="TargetRestrictByLayer={Default='ALL',Air='AIR',Land='LAND',Seabed='FLOOR',Sub='SUB',Water='SEA'},";
    else if (i%4==1) s+="TargetRestrictByLayer={Air='HIGHALTAIR, UNTARGETABLE',Default='UNTARGETABLE'},";
    else if (i%4==2) s+="TargetRestrictByLayer={Default='',Land='',Seabed='',Sub='ANY'},";
    return s+"}";
}

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    d.Describe();
    d.Run(abilitytypes::Format);
    if (argc>1 && std::string(argv[1])=="--input") {
        _setmode(_fileno(stdin),_O_BINARY);
        std::string name,kind;
        while (d.Read(name,kind)) {
            Check(kind=="WeaponBlueprint");
            d.Make(name);
            d.LoadWeapon();
            d.Trace();
            d.Print();
            d.Drop(false);
        }
        return 0;
    }
    int n=argc>1 ? std::atoi(argv[1]) : 128;
    for (int i=0;i<n;++i) {
        d.Make("test/"+std::to_string(i));
        for (int k:{i,i+5}) {
            d.Run(Input(k));
            d.LoadWeapon();
            d.Trace();
            d.Print();
        }
        d.Drop(i%2!=0);
    }
    return 0;
}
} // namespace weaponbp
