#pragma once
#include "userorders_fixture.h"
#include <string>

namespace hudability {
using namespace userorders;

constexpr const char* script=R"lua(
result='-'
local function start(mode,data)
    result=mode..'/'..data.name..'/'..(data.AbilityId or '-')
end
function import(path)
    assert(path=='/lua/ui/game/commandmode.lua')
    return {StartCommandMode=start}
end
)lua";

struct Trial {
    U i;
    U Fixed() const { return i%5; }
    U Mouse() const {
        constexpr U buttons[]={1,2,0,3,1,~0u,1};
        return buttons[i/5%7];
    }
    U Type() const { return i%4; }
    U Selection() const { return i/4%3; }
    U Source() const { return i/9%17; }
    bool Button() const { return (i&16)!=0; }
    bool Primary() const { return !(i&32); }
    U AbilityCount() const { return i%6; }
    std::string Blueprint(U index) const {
        if (index==1) return "COMMAND";
        if (index==2) return std::string("cloak\0developer",15);
        if (index==3) return "long_ability_identifier";
        return Id();
    }
    std::string Lookup() const {
        switch ((i/6)%7) {
        case 0:return Id();
        case 1:return "command";
        case 2:return "COMMAND";
        case 3:return "cloak";
        case 4:return Blueprint(2);
        case 5:return Blueprint(3);
        default:return "";
        }
    }
    std::string Action() const {
        constexpr const char* names[]={"RULEUCC_Reclaim","RULEUCC_Capture","RULEUCC_Repair",
            "RULEUCC_Dive","RULEUCC_SiloBuildNuke","RULEUCC_SiloBuildEMP","RULEUCC_SiloBuildAntiNuke",
            "RULEUCC_SiloBuildRedirectNuke","RULEUCC_Attack","RULEUCC_Move","RULEUCC_Stop","RULEUCC_Transport",
            "RULEUCC_Teleport","RULEUCC_Nuke","RULEUCC_Jump","RULEUCC_Ferry","RULEUCC_Patrol",
            "RULEUCC_Guard","RULEUCC_EMP","RULEUCC_Ability","RULEUCC_Invalid","unknown","RULEUCC_KillSelf"};
        return names[i%(sizeof(names)/sizeof(*names))];
    }
    std::string Behavior() const {
        switch (i/23%5) {
        case 0:return "StandardOrderBehavior";
        case 1:case 2:return "MomentaryOrderBehavior";
        case 3:return "AlternativeBehavior";
        default:return {};
        }
    }
    std::string Setup() const {
        auto command="result='-' UIOrdersTable={"+Action()+"={";
        if (!Behavior().empty()) command+="behavior='"+Behavior()+"'";
        return command+"}}";
    }
    const char* KeyArgument() const {
        constexpr const char* text[]={"ACU_HUNKER","EscapePod","Ability\\Long_Ability_Identifier",
                                      "overcharge","RadaROverdriveXP","charge"};
        return text[(i/13)%6];
    }
    bool Detached() const { return i%13==1; }
    std::string Id() const {
        constexpr const char* names[]={"acu_hunker","overcharge","radaroverdrivexp","point_defense_hunker",
                                       "escapepod","teleport","","charge"};
        return names[(i/7)%8];
    }
};

template<class Runner> int RunTrials(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Trial t{i};
        Runner session(t);
        session.Lookup(t);
        session.Test(t);
        session.Order(t);
        session.FixedButton(t);
        session.Hotkey(t);
    }
    return 0;
}
} // namespace hudability
