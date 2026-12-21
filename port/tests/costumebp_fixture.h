#pragma once
#include "blueprint_vm.h"
#include "blueprint_catalog.h"

namespace costumebp {
void Setup();
void Finish();
void Archive(int n);
std::string Apply(bptest::Environment&,bool set);
inline const char* keys[]{"", "NAVAL","naval","NAV","AIR","a long category name","a long category names"};
inline std::string Input(int i) {
    bool set=i%2;
    std::string s=set ? "{Costumes={" : "{EntityMesh='unit.mesh',";
    if (!set) {
        if (i%3) s+="CostumeCategories={'AIR','NAVAL','a long category name','NAVAL',''},";
        s+="Ornaments={";
    }
    for (int j=0;j<(i/2)%11;++j) {
        if (!(j%3)) s+="{},";
        else if (set) s+="{CostumeName='costume_"+std::to_string(i+j)+
            "',RequiredUnitCategories={'MOBILE','AIR'},DisallowedUnitCategories={'NAVAL'},"
            "Buffs={'buff1','very_long_buff_name'}},";
        else s+="{BoneName='Root',OrnamentMesh='mesh_"+std::to_string(i+j)+
            "',Scale=0.25,Offset={x=0,y=5.5,z=-0.5},Yaw=0.5,Pitch=1,Roll=-2},";
    }
    return s+"}}";
}
inline int Run(int argc,char** argv) {
    const int n=argc>1 ? std::atoi(argv[1]) : 256;
    Setup();
    {
        bptest::Environment env;
        for (int i=0;i<n;++i) {
            env.Synthetic(Input(i));
            bptest::Print(Apply(env,bool(i%2)),false);
        }
    }
    Archive(n/2);
    Finish();
    return 0;
}
} // namespace costumebp
