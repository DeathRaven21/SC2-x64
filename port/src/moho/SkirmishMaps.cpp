#include "SkirmishMenu.h"
#include "gpg/ByteString.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho {
bool SkirmishMenu::MapAvailable(const SkirmishSetup::Map& candidate) const {
    // The setup catalog already filters packs. A controller may additionally
    // supply the live pack set used while cycling or rebuilding the dropdown.
    return !candidate.pack || !host.hasMapPack || host.hasMapPack(candidate.pack);
}

void SkirmishMenu::FillMapList() {
    if (host.fillMapList) return host.fillMapList();
    if (!menu) return;
    Visible("g_mapsel_dropdown",true);
    mapList.element=menu->Find("lb_mapsel_dropdown");
    if (!mapList.element) return;
    mapList.Clear();
    if (host.catalog) for (const auto& entry:host.catalog->Maps())
        if (MapAvailable(entry)) mapList.Append(entry.name.c_str());
}

void SkirmishMenu::ClearReady(GSMGameData& game) {
    if (Current() && host.session->Active())
        for (auto& entry:game.mPlayers) entry.second.mUnknown2D=false;
}

void SkirmishMenu::SubmitMap(bool clearReady) {
    if (!map || !Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    game.mUnknown48=map->id.c_str();
    game.mUnknown64=map->scenario.c_str();
    if (clearReady && multiplayer && Current() && host.session->Active() && Current()) ClearReady(game);
    SubmitGame(game);
}

void SkirmishMenu::SubmitGame(const GSMGameData& game) {
    if (!Current()) return;
    const auto player=host.session->LocalPlayer().mUnknown10;
    if (host.submitGame) host.submitGame(game,player);
    else host.session->SubmitGame(game,player);
}

void SkirmishMenu::ApplyMap() {
    if (host.applyMap) return host.applyMap();
    SubmitMap(false);
}

void SkirmishMenu::SelectMap(int index) {
    if (!host.catalog || unsigned(index)>=host.catalog->Maps().size()) return;
    map=&host.catalog->Maps()[index];
    SubmitMap(true);
    DisplayMap();
}

void SkirmishMenu::CycleMap(bool next) {
    if (!map || !host.catalog || host.catalog->Maps().empty()) return;
    const auto& entries=host.catalog->Maps();
    auto id=next?gpg::STR_ToLower(map->id.c_str()):map->id;
    auto it=std::find_if(entries.begin(),entries.end(),[&](const auto& item) { return item.id==id; });
    for (auto remaining=entries.size();remaining;--remaining) {
        if (next) {
            if (it==entries.end() || ++it==entries.end()) it=entries.begin();
        } else {
            if (it==entries.begin()) it=entries.end();
            --it;
        }
        if (MapAvailable(*it)) {
            map=&*it;
            DisplayMap();
            return;
        }
    }
}

void SkirmishMenu::SyncMap() {
    if (host.syncMap) return host.syncMap();
    if (!Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    auto* selected=host.catalog?host.catalog->FindMap(game.mUnknown48):nullptr;
    if (!selected && host.catalog && Current() && !host.session->Active()) {
        auto id=gpg::STR_ToLower(game.mUnknown48.c_str());
        for (const auto& item:host.catalog->OtherMaps()) if (item.id==id) {
            selected=&item;
            break;
        }
    }
    if (!selected) return LockedMap();
    map=selected;
    DisplayMap();
}

void SkirmishMenu::HidePositions(int first) {
    for (int i=first;i<=(host.controller?4:8);++i)
        Visible(gpg::STR_Printf("topdown%d_posbg",i).c_str(),false);
}

void SkirmishMenu::LockedMap() {
    map=nullptr;
    name.clear();
    if (!menu) return;
    if (auto* label=menu->Find(host.controller?"set1_label":"label_map")) {
        constexpr auto key="locked_dlc_map_warning";
        label->style.text=host.localize?host.localize("x360_warning",key):key;
    }
    Visible("mapshot",false);
    Visible("startpos",false);
    HidePositions(1);
}

void SkirmishMenu::Resize() {
    if (!host.controller) RefreshMapPreview();
}

void SkirmishMenu::RefreshMapPreview() {
    name.clear();
    DisplayMap();
}

void SkirmishMenu::DisplayMap() {
    if (host.displayMap) return host.displayMap();
    if (!map || !menu || name==map->id) return;
    name=map->id;
    if (host.controller) {
        if (auto* label=menu->Find("set1_label")) {
            std::string tag=host.localize?host.localize("skirmish_menu","map_tag"):"map_tag";
            label->style.text=tag+map->name;
        }
    } else if (auto* label=menu->Find("label_map")) label->style.text=map->name;
    auto preview=[&](const char* key,const std::string& path) {
        auto* image=menu->Find(key);
        if (image && !path.empty()) {
            image->SetVisible(true);
            image->style.image.SetTexture(*image,host.device,path.c_str(),host.textures);
        }
        return image;
    };
    preview("mapshot",map->mapshot);
    auto* positions=preview("startpos",map->minimap);
    if (map->save.find("skirmish")!=std::string::npos) return;
    bool show=true;
    if (Current()) {
        GSMGameData game;
        host.session->ReadGame(game);
        if (!host.controller) show=!gpg::ByteString::StartsWithNoCase(game.mSpawn.c_str(),"random");
    }
    int index=0;
    for (const auto& point:map->starts) {
        auto* marker=menu->Find(gpg::STR_Printf("topdown%d_posbg",++index).c_str());
        if (!marker) continue;
        marker->SetVisible(show);
        if (!show || !positions || !map->width || !map->height) continue;
        const auto& r=positions->rect;
        // Project into the start-position image, truncating the center first.
        // The controller markers are pins whose bottom edge rests on the point.
        int x=int(r.x0+static_cast<long double>(point.x)/map->width*(r.x1-r.x0));
        int y=int(r.y0+static_cast<long double>(point.z)/map->height*(r.y1-r.y0));
        int half=(marker->rect.x1-marker->rect.x0)/2;
        int height=marker->rect.y1-marker->rect.y0;
        int top=host.controller?y-height:y-height/2;
        int bottom=host.controller?y:y+height/2;
        marker->SetRect({x-half,top,x+half,bottom},true);
    }
    HidePositions(index+1);
}
} // namespace Moho
