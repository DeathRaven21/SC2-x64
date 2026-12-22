#pragma once
#include "gsmsession_fixture.h"

namespace gsmsession {
inline const char* const scInit=R"(
function import(path)
    return {
        SetupCampaignSession=function(scenario,name,count,one,two,three)
            scenario.Options={Prior='present'}
            return {scenarioInfo=scenario,scenarioMods={path},teamInfo={{name,count,one,two,three}},
                    RandomSeed=93217,createReplay=true,playerName=name}
        end,
        GetOfficialDLCModForSession=function()
            calls=calls+1
            if giveMods then return {id='fixture',path=path} end
        end
    }
end
)";
struct SCTrial : Trial {
    SCTrial(Trial t):Trial(t) {}
    std::string Path() const { return std::string("/maps/")+Map()+"/"+Map()+"_scenario.lua"; }
    std::string Victory() const { return i&2?"annihilation":"demoralization"; }
    std::string Spawn() const { return i%3?"fixed":"random"; }
    std::string Fog() const { return i%2?"Off":"On"; }
    std::string Prebuilt() const { return i&4?"On":"Off"; }
    std::string Rush() const { return i%7?"10":"Off"; }
    int Cap() const { return int(i%7)*150-5; }
    int Difficulty() const { return int(i%5)-1; }
    int Speed() const { return int(i%7)-3; }
    bool Adjustable() const { return i%3==0; }
    bool Allow() const { return i&8; }
    bool NoNIS() const { return i&16; }
    bool ForceNoNIS() const { return i%5==3; }
    bool DLC() const { return i%4!=0; }
    bool Mods() const { return i%3==1; }
    bool Replays() const { return i%3==2; }
    Byte Limit() const {
        if (!std::strcmp(Map(),"tiny")) return 1;
        return Large()?8:4;
    }
    Byte Start(U j) const {
        if (j==0 && i%11==6) return 255;
        if (!std::strcmp(Map(),"longname") && i%3==1 && j==1) return Limit();
        return Byte((Limit()-1-j)%Limit());
    }
    int Team(U j) const { return int((j+i/5)%4)-1; }
    int Color(U j) const { return int(j*4+i%5)-2; }
    int ArmyColor(U j) const { return int(j*2+i%4)+1; }
    bool Ready(U j) const { return i%4 || j%2; }
    bool Civilian(U j) const { return j>=Humans() && i%3==1; }
    std::string AI(U j) const { return (i+j)%2?"hard":"custom_economy"; }
    std::string Group(U j) const {
        if ((i+j)%5==3) return "explicit_army_"+std::to_string(j);
        return (i+j)%2?"":"Uninitialized";
    }
    std::vector<std::pair<std::string,std::string>> Fields(U j) const {
        if ((j+i)%3==0) return {{"Faction","old"},{"ArmyName","old"},{"theme","orange"}};
        if ((j+i)%3==1) return {{"CustomVariableForPlayer","large descriptive value"}};
        return {};
    }
    std::vector<std::string> Options() const {
        switch (i%4) {
        case 1:return {"EXPERIMENTAL"};
        case 2:return {"SEA","AIR","LONGNAME_CATEGORY"};
        default:return {};
        }
    }
    int ProfileIndex() const { return i%4==0?3:1; }
    std::string Profile() const {
        if (i%7==0) return "nil";
        if (i%7==1) return "{}";
        return "{current="+std::to_string(ProfileIndex())+",profiles={{name='fake'}}}";
    }
    std::string InitVM() const { return Mods()?"calls=0 giveMods=true":"calls=0 giveMods=false"; }
};
inline void Muted(U id,bool on) { std::printf(" mute%u.%u",id,unsigned(on)); }
inline void Settings(bool noNIS,int loading,int calls) {
    std::printf(" set%u.%d.%d",unsigned(noNIS),loading,calls);
}
} // namespace gsmsession
