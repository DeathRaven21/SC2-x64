#pragma once
#include "abilitytypes_fixture.h"
#include "blueprint_data.h"

namespace abilitybp {
inline std::string Prepare(int i) {
    const char* conditions[]={"EAACT_None","EAACT_BuildProgress","EAACT_CheckUnitState","EAACT_Resource"};
    const char* states[]={"UNITSTATE_Attacking","GuardBusy","0","1","-1","63","64","65","255","256",
                          "invalid","UNITSTATE_Ferrying","UNITSTATE_Immobile|Moving","busy","Hold","0x1f","54","33"};
    auto state=[&](int j) { return std::string("'")+states[(i+j)%18]+"'"; };
    std::string s="input={extra=7";
    if (i%12) {
        s+=",BlueprintId='UPPER\\\\ID/"+std::to_string(i)+"'";
        s+=",CommandType='EACT_CommandMode',UICommandTargetType={EAUICTT_Ground=true,EAUICTT_Enemy=true}";
        s+=",ActivationConditions={{ConditionType='"+std::string(conditions[i%4])+
              "',UnitStateRestrictions={"+state(0)+","+state(3)+"}},{ConditionType='EAACT_Resource',UnitStateRestrictions={"+state(4)+"}}}";
        s+=",UnitStates={OnActivate={Enable={"+state(7)+",'Attacking'},Disable={"+state(2)+"}},"+
             "OnDeactivate={Enable={"+state(1)+","+state(2)+"},Disable={"+state(5)+"}}}";
        s+=",Buffs={'one','another_buff_which_is_long'},Effects={OnActivate={{Bones={'left'},Emitters={'test.bp'}}}}";
        s+=",DisplayName='test',ScriptModule='fixture_module',OrderBitmapId='id',RunScript='start',ActivatedDisplayName='end'";
        s+=",Cooldown="+std::to_string(i)+".25,ActivationRetriggerDelay=1.5,Duration=2,MaxRange=-3";
        s+=",InitiallyEnabled=false,RefreshUIOnActivate=true,ShowCmdButtonWhenDisabled=true";
        if (i%5==0) s+=",ActivateOnBuildProgress='bad',CanUseDuringNoRush=false";
    }
    return s+"}";
}

template<class Driver> int Run(int argc,char** argv) {
    Driver test;
    test.Metadata();
    test.Run(abilitytypes::Format);
    if (argc>1 && std::string(argv[1])=="--input") {
        std::string path,kind;
        while (test.Read(path,kind)) {
            bpdata::Check(kind=="AbilityBlueprint");
            test.Make(path);
            test.Load();
            test.Trace();
            test.Drop();
        }
        return 0;
    }
    int count=argc>1 ? std::atoi(argv[1]) : 128;
    for (int i=0;i<count;++i) {
        std::string name="unit/ability/"+std::to_string(i);
        if (i%2) name+="/with_a_long_id";
        if (i%3==0) { name+='\0'; name+="ignored"; }
        test.Make(name);
        test.Run(Prepare(i));
        test.Load();
        test.Trace();
        if (i%4==0) {
            test.Run("input={UnitStates={OnActivate={Enable={'Moving'},Disable={'Refueling'}}},"
                     "ActivationConditions={{ConditionType='EAACT_CheckUnitState',UnitStateRestrictions={'Immobile'}}}}");
            test.Load();
            test.Trace();
        }
        test.Drop();
    }
    return 0;
}
} // namespace abilitybp
