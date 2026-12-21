#pragma once
#include "blueprint_vm.h"

namespace ruleitems {
struct Case { const char* name; const char* fields; };
inline constexpr Case items[]{
    {"Vendor","DisplayName='A',CostumeItems={'a','b'},WeaponItems={'c'}"},
    {"VendorCostumeItem","Price=32.5,CostumeSet='outfit',Icon='icon.dds'"},
    {"VendorWeaponItem","Price=5,WeaponLabel='label',DisplayName='Bolt'"},
    {"Ability","CommandType='EACT_CommandMode',Buffs={'unit_buff'},UnitStates={OnActivate={Enable={'Attacking'}}}"},
    {"Platoon","GlobalSquads={{Category='MOBILE',Squad='Attack',UnitMin=1,UnitMax=5}}"},
    {"AnimTree","StartStateID=19,AnimTreeStates={{StateID=19,StateName='open',NodeType='BasicAnim'}}"},
    {"RawAnim","ScaName='motion.sca',PlaybackSpeed=1.25,BlendInTime=2,Events={Events={{Trigger='OnStart',Type='PlaySound'}}}"},
    {"AnimPack","RawAnimEntries={{RawAnimName='raw',Likelihood=3},{RawAnimName='absent',Likelihood=2}}"},
    {"EntityCostume","CostumeCategories={'AIR','NAVAL'},Ornaments={{BoneName='Root',Scale=0.75}}"},
    {"EntityCostumeSet","Costumes={{CostumeName='alternate',Buffs={'armour'}}}"}
};
template<class Driver> int Run(unsigned count) {
    for (unsigned i=0;i<count;++i) {
        unsigned kind=i%10;
        auto& sample=items[kind];
        std::string name="Register"+std::string(sample.name)+"Blueprint";
        std::string id=(i/10%2 ? "/Path/Mods/a\\\\long_name_" : "A")+std::to_string(i);
        std::string first="__active_mods={{shadowdir='mods/'}} ";
        if (kind==7) first+="RegisterRawAnimBlueprint{BlueprintId='raw',PlaybackSpeed=0.5} ";
        first+="a={BlueprintId='"+id+"',Extra='kept',Description='one',Source='source.bp',"+sample.fields+"} "+name+"(a)";
        Driver session(first);
        auto result=session.Record(kind);
        session.Exec("b={BlueprintId=string.lower(a.BlueprintId),Description='two'} "+name+"(b)");
        result+=session.Record(kind);
        session.Exec(name+"{BlueprintId='SECOND',Description='three'} saved={a,b}");
        result+=session.Record(kind)+session.Global("saved");
        bptest::Print(result,false);
    }
    return 0;
}
} // namespace ruleitems
