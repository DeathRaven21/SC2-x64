#include "SkirmishMenu.h"
#include "Localization.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
namespace {
template<class T> bool Change(T& current,const T& next) {
    bool changed=current!=next;
    current=next;
    return changed;
}

bool ApplySetting(GSMGameData& game,const SkirmishMenu::Option& option,const std::string& key) {
    const auto& name=option.key;
    if (name=="Victory") return Change(game.mVictory,key);
    if (name=="UnitCap") {
        const auto& value=option.controllerOverride.empty()?key:option.controllerOverride;
        return Change(game.mUnitCap,std::atoi(value.c_str()));
    }
    if (name=="TeamSpawn") return Change(game.mSpawn,key);
    if (name=="NoRushOption") return Change(game.mUnknown138,key);
    if (name=="FogOfWar") return Change(game.mUnknown100,key);
    if (name=="GameSpeed") {
        // Only the numeric speed affects the change announcement. The
        // adjustable flag can change independently at normal speed.
        const float previous=float(game.mUnknownD8);
        game.mUnknownD8=key=="fast"?4:1;
        game.mUnknownDC=key=="adjustable";
        return previous!=float(game.mUnknownD8);
    }
    if (name=="CheatsEnabled") return Change(game.mUnknownD0,key=="true");
    if (name=="Observers") return Change(game.mUnknown154,key=="Allowed");
    if (name=="PrebuiltUnits") return Change(game.mUnknown11C,key);
    return false;
}
} // namespace

void SkirmishMenu::AnnounceOption(const std::string& label,const std::string& value) {
    constexpr auto key="host_changed_settings";
    auto message=host.localize?host.localize("skirmish_menu",key):std::string(key);
    auto line=gpg::STR_Printf("%s: %s-> %s",message.c_str(),label.c_str(),value.c_str());
    if (Current() && host.sendChat) host.sendChat(true,line.c_str());
    AppendChat(line);
}

void SkirmishMenu::ApplyOptions(GSMGameData& game,bool initial) {
    if (host.applyOptions) return host.applyOptions(game,initial);
    bool announced=false;
    for (const auto& option:options) {
        if (unsigned(option.selected)>=option.values.size()) continue;
        const auto& value=option.values[option.selected];
        const bool changed=ApplySetting(game,option,value.key.c_str());
        if (!initial && multiplayer && Current() && host.session->Active() && changed) {
            auto label=host.lua?LOC(host.lua,option.label.c_str()):option.label;
            AnnounceOption(label,value.name);
            announced=true;
        }
    }
    if (announced && multiplayer && Current() && host.session->Active()) ClearReady(game);
    game.mUnknown1B7=DLC();
    SubmitGame(game);
}
} // namespace Moho
