#pragma once
#include "blueprint_vm.h"

namespace ruleskirmish {
struct Case { const char* name; const char* fields; };
inline constexpr Case items[]{
    {"Engineer","UnitToBuild='foo',BuilderIds={'fixture','another'},Alliance='Ally'"},
    {"Factory","FactoryType='land',Platoons={{{UnitId='fixture',NumToBuild=3}}, {}}"},
    {"Form","PlatoonTemplate='defenders',PlatoonBehavior='Hunt'"},
    {"Response","ResponseType='SetFlag',ResponseCountMaximum=23,ResponseGroups={'accept','reject'}"},
    {"Base","BaseItemGroups={'foo','bar'},ListItems=true,MaxEngineers=5"},
    {"Archetype","StartingBases={'seed'},ExpansionRange=48.25,UseStartEngineerItems=true"}
};
template<class Driver> int Run(unsigned count) {
    for (unsigned i=0;i<count;++i) {
        unsigned kind=i%6;
        auto& sample=items[kind];
        std::string name="RegisterAiSkirmish"+std::string(sample.name)+"Blueprint";
        Driver session("RegisterAiSkirmishBaseBlueprint{BlueprintId='seed'}");
        session.Seed();
        std::string id=(i/6%2 ? "Long/Path/MiXED_Case_" : "ID_")+std::to_string(i);
        std::string first="input={BlueprintId='"+id+"',Extra=true,"+sample.fields;
        if (kind<3) {
            first+=",Conditions={{{ConditionCategoryStringOne='LAND',ConditionCategoryStringTwo='AIR'},{}},"
                   "{{ConditionCategoryStringOne='AIR,LAND',ConditionCategoryStringTwo='LAND -AIR'}}}";
        } else if (kind==3) {
            first+=",ResponseData={name='test',n="+std::to_string(i)+",inner={false,'text'}}";
        }
        session.Exec(first+"} "+name+"(input)");
        auto result=session.Record(kind);
        std::string second="input={BlueprintId=string.lower(input.BlueprintId),Description='second'";
        if (kind==3) second+=i/6%2 ? ",ResponseData=false" : ",ResponseData=0";
        if (kind<3 && i/6%3==2) second+=",Conditions={{{ConditionCategoryStringTwo='LAND'}}}";
        session.Exec(second+"} "+name+"(input)");
        result+=session.Record(kind);
        bptest::Print(result,false);
    }
    return 0;
}
} // namespace ruleskirmish
