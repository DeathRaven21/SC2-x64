#pragma once
#include "blueprint_vm.h"

namespace ruleentities {
template<class Driver> int Run(unsigned count) {
    const char* names[]{"Unit","Prop","Projectile","Mesh"};
    for (unsigned i=0;i<count;++i) {
        unsigned kind=i%4;
        std::string fn="Register"+std::string(names[kind])+"Blueprint";
        std::string id=(i/4%2 ? "ITEM_" : "Name/With\\\\MixedCase_")+std::to_string(i);
        std::string script="__active_mods={{shadowdir='mods/'}} "
            "input={BlueprintId='ABC/Mods/"+id+"',Source='mods//units/foo_unit.bp',"
            "General={BuildIconPage=12,BuildIconIndex=21,BuildIconSortPriority=99},"
            "Categories={'LAND','AIR','LAND'},SizeX=3.25,SizeZ=2.25,Description='fixture',"
            "Economy={BuildableCategory={'ALLUNITS LAND'}},Build={BuildModifiersExclusionCategory={'AIR'}},"
            "StrategicIconName='icon"+std::to_string(i)+"',"
            "Display={MeshBlueprint='foo.mesh'},LODs={{MeshName='mesh.scm'}}} "+fn+"(input)";
        entitytest::trace.clear();
        Driver session(script,i/8%2!=0);
        auto result=session.Record(kind);
        session.Exec("input={BlueprintId='"+id+"',Categories={'NAVAL'},Description='next'} "+fn+"(input)");
        session.Publish();
        result+=session.Record(kind);
        session.Exec(fn+"{BlueprintId='other',Categories={'AIR','STRUCTURE'},"
            "General={BuildIconPage=3,BuildIconIndex=7,BuildIconSortPriority=2}}");
        session.Publish();
        result+=session.Record(kind);
        for (auto* name:{"LAND","AIR","NAVAL","ALLUNITS","ALLPROJECTILES","STRUCTURE","other"})
            result+=session.Lookup(name);
        bptest::Print(result+bpdata::Text(entitytest::trace),false);
    }
    return 0;
}
} // namespace ruleentities
