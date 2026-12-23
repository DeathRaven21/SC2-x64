#pragma once
#include "userorders_fixture.h"
#include <string>

namespace hudability {
using namespace userorders;

constexpr const char* script=R"lua(
result='-'
function LOC(key) return "message/"..key end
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
    U ControllerCommand() const {
        constexpr U ids[]={1,2,4,0x4000000,0x80000000,0x4000000,0x40,0x40000,0x5,0x10,0x4000000,
                           0x42,0x14,0x41,0x4000004,0x80000004,0x4000000,0x3};
        return ids[(i/4)%(sizeof(ids)/sizeof(*ids))];
    }
    std::string ControllerTable() const {
        std::string config="result='-' local d={";
        if (i%13!=1) config+="behavior='"+(i%17==7?std::string():Behavior())+"',";
        if (i%3!=0) config+=i%5==2?"warningText='',":"warningText='<LOC ord>confirm this order',";
        config+="} UIOrdersTable={RULEUCC_Move=d,RULEUCC_Stop=d,RULEUCC_Attack=d,"
                "RULEUCC_Repair=d,RULEUCC_KillSelf=d,RULEUCC_Patrol=d,controller_base_id=d}";
        if (i%19==1) config+=" UIOrdersTable={}";
        return config;
    }
    bool DoConfirm() const { return i%7!=1; }
    U OnConfirm(U current) const {
        if (i%11==1) return 0x80000000u;
        if (i%11==3) return 0x4000000;
        if (i%11==5) return 4;
        return current;
    }
    bool CheckDirect() const { return i%23==9; }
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

inline std::string Caption(const char* table,const char* key) {
    if (table) std::abort();
    std::printf("label[%s] ",key);
    return std::string("caption/")+key;
}
inline void Dialog(const char* text,const char* ok,const char* cancel) {
    std::printf("dialog[%s/%s/%s] ",text,ok,cancel);
}
inline void State(U current,const char* ability) {
    std::printf("controller[%x/%s] ",current,ability);
}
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
        session.Controller(t);
    }
    return 0;
}
} // namespace hudability
