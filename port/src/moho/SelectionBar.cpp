#include "SelectionBar.h"
#include "ConstructionCatalog.h"
#include "SimVectorInsert.h"
#include "UISceneDraw.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
#include <algorithm>

namespace Moho::ui {

// The selection panel's domain follows the unit's movement. It includes
// surfacing submarines in the water group (0xbe68d6..0xbe6955).
const char* SelectionBar::Background(const RUnitBlueprint& bp) {
    switch (bp.mPhysics.mMotionType) {
    case RULEUMT_Land: case RULEUMT_Amphibious:
    case RULEUMT_AmphibiousFloating: case RULEUMT_Hover: return "land";
    case RULEUMT_Air: return "air";
    case RULEUMT_Water: case RULEUMT_SurfacingSub: return "sea";
    default: return nullptr;
    }
}

bool SelectionBar::Refresh(UserOrderContext& client) {
    auto selection=client.Selected();
    return Rebuild(selection,construction::Builders(client).empty());
}
bool SelectionBar::Rebuild(const UserSelection& selection,bool show) {
    // 0xbe5ae0 groups in first appearance order, using the blueprint name.
    groups.clear();
    if (offset+slots.size()>selection.size()) offset=0;
    if (auto* unit=hover.Get(); unit && !selection.count(unit)) hover.Set(nullptr);
    if (show) {
        for (const auto& entry:selection) {
            auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
            auto* bp=unit && unit->mBlueprint ? unit->mBlueprint->AsUnit() : nullptr;
            if (!bp) continue;
            auto group=std::find_if(groups.begin(),groups.end(),[&](const Group& g) {
                return g.blueprint->mBlueprintId==bp->mBlueprintId;
            });
            if (group==groups.end()) {
                // 0xbe8090, 0xbe83f0 use the original 160-byte slot limit.
                group=SimVectorInsert<160>(groups,groups.size(),Group{bp,{}});
            }
            group->units.try_emplace(unit,unit);
        }
    }
    if (offset>=groups.size()) offset=0;
    Fill();
    return !groups.empty();
}

void SelectionBar::Fill() {
    arrows={};
    slots={};
    for (unsigned i=0;i<slots.size() && offset+i<groups.size();++i) {
        auto& group=groups[offset+i];
        auto* unit=dynamic_cast<UserUnit*>(group.units.begin()->second.Get());
        slots[i]={Kind::SelUnitButton,i+1,unsigned(group.units.size()),group.blueprint,unit};
    }
}

bool SelectionBar::Scroll(int delta) {
    auto limit=groups.size()>slots.size() ? unsigned(groups.size()-slots.size()) : 0;
    auto next=unsigned(std::clamp(std::int64_t(offset)+delta,std::int64_t(0),std::int64_t(limit)));
    if (next==offset) return false;
    offset=next;
    Fill();
    return true;
}

UserSelection SelectionBar::Members(const Action& a,bool exclude) const {
    UserSelection result;
    if (a.kind!=Kind::SelUnitButton || !a.blueprint || !a.index || a.index>slots.size() ||
        slots[a.index-1].blueprint!=a.blueprint) return result;
    // Right clicks gather every other group, including off-screen groups.
    for (auto& group:groups) if ((group.blueprint==a.blueprint)!=exclude)
        for (auto& entry:group.units) if (auto* unit=entry.second.Get())
            result.try_emplace(unit,unit);
    return result;
}

bool SelectionBar::Activate(UserOrderContext& client,const Action& a,bool rightClick) {
    if (a.kind==Kind::SelScrollLeft || a.kind==Kind::SelScrollRight)
        return Scroll(a.kind==Kind::SelScrollLeft ? -1 : 1);
    if (a.kind!=Kind::SelUnitButton || !a.index || a.index>slots.size() ||
        !a.blueprint || slots[a.index-1].blueprint!=a.blueprint) return false;
    auto members=Members(a,rightClick);
    client.Select(members,true);
    return true;
}

void SelectionBar::Hover(const Action& a) {
    // Resolve again through the group's weak links if a frame expired the
    // unit under the pointer since it was last drawn.
    UserEntity* unit=nullptr;
    if (a.kind==Kind::SelUnitButton && a.index && a.index<=slots.size() &&
        offset+a.index<=groups.size() && slots[a.index-1].blueprint==a.blueprint) {
        for (auto& entry:groups[offset+a.index-1].units) {
            unit=entry.second.Get();
            if (unit) break;
        }
    }
    if (hover.Get()!=unit) hover.Set(unit);
}

SelectionBar::Action SelectionBar::Hit(int x,int y) const {
    auto hit=[&](const Action& a) {
        return a.control && a.control->enabled && a.control->Hit(x,y);
    };
    for (auto& a:arrows) if (hit(a)) return a;
    for (auto& a:slots) if (hit(a)) return a;
    return {};
}

bool SelectionBar::Update(Scene& scene,ScenePainter& painter,UserOrderContext& client) {
    scene.visible=Refresh(client);
    return !scene.visible || Paint(scene,&painter);
}

bool SelectionBar::Paint(Scene& scene,ScenePainter* painter) {
    auto arrow=[&](unsigned i,const char* name,Kind kind,bool visible) {
        if (auto* control=scene.Find(name)) {
            control->SetVisible(visible);
            if (visible) arrows[i]={kind,0,0,nullptr,nullptr,control};
        }
    };
    arrow(0,"selectbar_leftarrow",Kind::SelScrollLeft,CanScrollLeft());
    arrow(1,"selectbar_rightarrow",Kind::SelScrollRight,CanScrollRight());

    constexpr auto empty="/textures/ui/common/pc/10_7/ingame/slot_bgs/empty.dds";
    for (unsigned i=0;i<slots.size();++i) {
        auto suffix=std::to_string(i+1);
        auto* slot=scene.Find(("selectbar_slot"+suffix).c_str());
        auto* icon=scene.Find(("selectbar_unit"+suffix).c_str());
        auto* label=scene.Find(("selectbar_countslot"+suffix).c_str());
        if (!slot || !icon || !label) return false;
        auto& a=slots[i];
        slot->enabled=a.blueprint!=nullptr;
        auto& images=slot->style.textures;
        for (int k=0;k<4;++k) images[k]=empty;
        if (a.blueprint) {
            a.control=slot;
            slot->SetVisible(true);
            label->style.text=std::to_string(a.count);
            icon->style.textures[0]="/textures/ui/common/icons/hud/units/"+a.blueprint->mBlueprintId+".dds";
            if (auto* domain=Background(*a.blueprint)) {
                std::string base="/textures/ui/common/pc/10_7/ingame/slot_bgs/";
                base+=domain;
                images[0]=base+"_u.dds";
                images[1]=base+"_o.dds";
                images[2]=base+"_w.dds";
            }
        } else {
            label->style.text.clear();
            icon->style.textures[0]=empty;
        }
        if (painter && (!painter->Prepare(*slot) || !painter->Prepare(*icon))) return false;
    }
    return true;
}
} // namespace Moho::ui
