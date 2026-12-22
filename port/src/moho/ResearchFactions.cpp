#include "ResearchFactions.h"
#include "UnitBlueprint.h"
#include "UserFrame.h"
#include "UserOrder.h"
#include "gpg/Str.h"

namespace Moho::ui {
bool ResearchFactions::Station(const UserOrderContext& orders,bool selected,std::string& faction) {
    auto visit=[&](const UserEntity* entity) {
        if (!entity || !entity->HasCategory(orders.rules,"RESEARCHSTATION")) return false;
        auto* unit=entity->mBlueprint?entity->mBlueprint->AsUnit():nullptr;
        if (!unit) return false;
        faction=gpg::STR_ToUpper(unit->mGeneral.mFactionName.c_str());
        current=faction=="UEF"?0:faction=="CYBRAN"?1:faction=="ILLUMINATE"?2:-1;
        return true;
    };
    if (!selected) return visit(orders.cursorTarget.Get());
    auto selection=orders.view.selected;
    for (auto& item:selection) if (visit(item.second.Get())) return true;
    return false;
}

void ResearchFactions::Collect(const UserOrderContext& orders) {
    auto index=unsigned(orders.view.army);
    const auto* army=orders.player?orders.player->Army(index):nullptr;
    if (!army) return;
    available.clear();
    available.insert(army->mVariable.mFaction);
    if (!orders.view.frames) return;
    gpg::fastvector_n<void*,100> entities;
    orders.view.frames->Scene().Query(0x100,entities);
    for (auto* object:entities) {
        const auto& unit=*static_cast<const UserEntity*>(object);
        if (((unit.mId.value>>20)&255)!=index || !unit.HasCategory(orders.rules,"RESEARCHSTATION"))
            continue;
        if (auto* bp=unit.mBlueprint?unit.mBlueprint->AsUnit():nullptr) {
            const auto& name=bp->mGeneral.mFactionName;
            available.insert(name=="Cybran"?1:name=="Illuminate"?2:0);
        }
    }
}

void ResearchFactions::Groups(Scene& tree) const {
    if (auto* single=tree.Find("g_faction")) single->SetVisible(available.size()<=1);
    if (auto* multiple=tree.Find("g_factionswitch")) multiple->SetVisible(available.size()>1);
}

Element* ResearchFactions::Logo(Scene& tree) const {
    auto* logo=tree.Find(available.size()==1?"faction":"faction_fsw");
    if (!logo || current<0 || current>=3) return nullptr;
    constexpr const char* paths[]{
        "/textures/ui/common/pc/frontend/skirmish/faction_uef.dds",
        "/textures/ui/common/pc/frontend/skirmish/faction_cybran.dds",
        "/textures/ui/common/pc/frontend/skirmish/faction_illuminate.dds"
    };
    logo->style.textures[0]=paths[current];
    return logo;
}

void ResearchFactions::Cycle(bool forward) {
    if (current>=0 && current<3) {
        for (int k=1;k<=2;++k) {
            int candidate=(current+(forward?k:3-k))%3;
            if (available.count(candidate)) { current=candidate;break; }
        }
    }
    dirty=true;
}
} // namespace Moho::ui
