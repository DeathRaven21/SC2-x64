#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace abilitytypes {
// The table comes from the reflected object. Sort stringified pairs so the
// test does not depend on machine-specific hash traversal order.
constexpr auto Format=R"lua(
function encode(x)
    if type(x)=='table' then
        local t={}
        for k,v in pairs(x) do t[#t+1]=encode(k)..'='..encode(v) end
        table.sort(t)
        return '{'..table.concat(t,',')..'}'
    elseif type(x)=='string' then
        return string.format('%q',x)
    else return tostring(x) end
end
)lua";

inline std::string Input(int trial) {
    int i=trial/16;
    if (!i) return "input={}";
    std::string name=i%2 ? "'an/oversized/name_for_the_ability_fixture'" : "'short'";
    std::string flag=i%3 ? "true" : "false";
    std::string number=std::to_string(i%7-3);
    std::string list=i%5 ? "{'a',"+name+",'b'}" : "{}";
    std::string state="{Enable="+list+",Disable={'MOVE'}}";
    std::string effect="{Bones="+list+",Emitters={"+name+"},Scale="+number+".5,Attached="+flag+",UseOwnerArmy=false}";
    std::string resource="{SourceAmount="+number+".25,SourceType="+name+",TargetAmount=123.5,TargetType='b'}";
    std::string command=i%4 ?
        "{Enable={RULEUCC_Move=true,RULEUCC_Guard=true,RULEUCC_Attack=false},Disable='RULEUCC_Stop'}" :
        "{Enable={Move=true,Guard=true,Attack=false},Disable='Stop'}";
    std::string weapon="{Enable="+list+",Disable={'w'},ToggleType='EAWTT_DisableAll'}";
    std::string fields[]={
        "{DisableAttackOnActivate=true,EnableAttackOnDeactivate="+flag+",IgnoreSteeringWhileActive=true}",
        "{OnActivate="+name+",OnDeactivate='anim2'}",
        state,
        "{OnActivate="+state+",OnDeactivate={Disable="+list+"},RestoreStatesOnDeactivate="+flag+"}",
        "{ConditionType="+std::to_string(i%4)+",UnitStateRestrictions="+list+"}",
        command,
        "{OnActivate="+command+",OnDeactivate={Enable='RULEUCC_Repair'},RestoreCommandCapsOnDeactivate=true,ClearCommandQueueOnActivate="+flag+"}",
        effect,
        "{OnActivate={"+effect+",{}},OnDeactivate={{Scale=0},"+effect+"},RemoveEffectsOnDeactivate="+flag+"}",
        resource,
        "{OnActivate="+resource+",OnDeactivate={TargetType="+name+"}}",
        state,
        "{OnActivate="+state+",OnDeactivate={Enable="+list+"}}",
        weapon,
        "{OnActivate="+weapon+",OnDeactivate={Disable="+list+"},AttackWithWeapon="+name+
            ",NewPrimaryWeapon='w2',AttackOnActivate=true,RestoreOriginalWeaponStates="+flag+"}",
        "{CollisionPushClassOverride="+number+",RestorePushClassOverride="+flag+"}"
    };
    if (i%11==0) return "input={unknown=1}";
    return "input="+fields[trial%16];
}

template<class Driver> int Run(int trials) {
    Driver d;
    d.Metadata();
    d.Run(Format);
    for (int i=0;i<trials;++i) {
        d.Run(Input(i));
        bool ok=d.Test(i%16);
        d.Run("result=encode(output)");
        std::printf("%d %d %s\n",i,ok,d.Result().c_str());
    }
    return 0;
}
} // namespace abilitytypes
