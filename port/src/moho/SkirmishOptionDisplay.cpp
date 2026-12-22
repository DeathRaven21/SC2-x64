#include "SkirmishMenu.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho {
namespace {
std::string OptionValue(const GSMGameData& game,const std::string& key) {
    if (key=="Victory") return game.mVictory;
    if (key=="UnitCap") return gpg::STR_Printf("%d",game.mUnitCap);
    if (key=="TeamSpawn") return game.mSpawn;
    if (key=="NoRushOption") return game.mUnknown138;
    if (key=="FogOfWar") return game.mUnknown100;
    if (key=="GameSpeed") return game.mUnknownDC?"adjustable":game.mUnknownD8>1?"fast":"normal";
    if (key=="CheatsEnabled") return game.mUnknownD0?"true":"false";
    if (key=="Observers") return game.mUnknown154?"Allowed":"None";
    if (key=="PrebuiltUnits") return game.mUnknown11C;
    return {};
}

bool MatchChoice(SkirmishMenu::Option& option,const std::string& key) {
    const auto& choices=option.values;
    for (unsigned i=0;i<choices.size();++i) {
        if (choices[i].key==key) {
            option.selected=int(i);
            return true;
        }
    }
    return false;
}
} // namespace

void SkirmishMenu::DisplayOption(const std::string& key,const std::string& value,
                                 const std::string& control) {
    auto* option=FindOption(key);
    if (!option || !MatchChoice(*option,value) || !menu) return;
    auto& name=option->values[option->selected].name;
    if (!host.controller || key=="Victory") {
        if (auto* label=menu->Find(control.c_str())) label->style.text=name;
    }
    if (!host.controller || (key!="Victory" && key!="NoRushOption")) return;
    auto* item=menu->Find(key=="Victory"?"set2_label":"set3_label");
    if (!item) return;
    const char* tag=key=="Victory"?"gametype_tag":"delay_combat_tag";
    auto prefix=host.localize?host.localize("skirmish_menu",tag):std::string(tag);
    item->style.text=prefix+name;
}

void SkirmishMenu::DisplayOptions(const GSMGameData& game) {
    if (host.displayOptions) return host.displayOptions(game);
    bool updateMap=false;
    for (auto& option:options) {
        auto label=option.index?gpg::STR_Printf("value%d",option.index):std::string{};
        if (host.controller && option.key=="Victory") label="label_gametype";
        if (option.key=="TeamSpawn") updateMap=true;
        MatchChoice(option,OptionValue(game,option.key));
        if (unsigned(option.selected)>=option.values.size()) continue;
        DisplayOption(option.key,option.values[option.selected].key,label);
    }
    if (!updateMap) return;
    auto* list=menu?menu->Find("lb_mapsel_dropdown"):nullptr;
    if (list && map) {
        mapList.element=list;
        auto& items=mapList.items;
        auto it=std::find(items.begin(),items.end(),map->name);
        if (it!=items.end()) {
            mapList.selected=int(it-items.begin());
            mapList.EnsureVisible(unsigned(mapList.selected));
        }
    }
    name.clear();
    DisplayMap();
}
} // namespace Moho
