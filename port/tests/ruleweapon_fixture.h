#pragma once
#include "blueprint_vm.h"

namespace ruleweapon {
template<class Driver> int Run(unsigned count) {
    constexpr const char* sizes[]{"nil","-3","1.95","4.25","0","'5'","false","-2.25","1073741824"};
    constexpr const char* racks[]{"nil","{}","{{},{},{}}","{Left={},Right={}}","false","'name'",
                                 "{{RackBone='a'},{RackBone='b'}}","{[1]=true,[3]=true}","{1,2,3,4,5}"};
    for (unsigned i=0;i<count;++i) {
        std::string id=i%2 ? "WPN\\\\Group_With_Long_Name" : "STD";
        Driver session("input={BlueprintId='"+id+"',MuzzleSalvoSize="+sizes[i%9]+",RackBones="+racks[i/9%9]+
            ",Damage=57,Label='first',FireTargetLayerCaps={Air='Air',Land='Land'},"
            "TargetRestrictByLayer={Air='AIR',Default='ALL'},Extra=7} "
            "setmetatable(input,{__index={MuzzleSalvoSize=18,RackBones={{},{}}}}) "
            "PostInitWeaponBlueprint(input) RegisterWeaponBlueprint(input)");
        auto result=session.Record();
        session.Exec("PostInitWeaponBlueprint(input)");
        result+=session.Record();
        session.Exec("input={BlueprintId=string.lower(input.BlueprintId),Damage=108,"
                     "MuzzleSalvoSize=8,RackBones={{},{}}} RegisterWeaponBlueprint(input)");
        result+=session.Record();
        session.Exec("PostInitWeaponBlueprint(input) PostInitWeaponBlueprint{BlueprintId='missing'}");
        result+=session.Record();
        bptest::Print(result,false);
    }
    return 0;
}
} // namespace ruleweapon
