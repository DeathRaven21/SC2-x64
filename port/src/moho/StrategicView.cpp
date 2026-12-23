#include "StrategicView.h"
#include "StrategicClumps.h"
#include "AniLuaInternal.h"
#include "ArmyVariableData.h"
#include "UserWorldView.h"
#include "DrawMath.h"
#include "MauiEvent.h"
#include "StrategicSettings.h"
#include <limits>

namespace Moho {
namespace {
void DropExpired(UserSelection& entries) {
    for (auto it=entries.begin();it!=entries.end();) {
        if (!it->second.Get()) it=entries.erase(it);
        else ++it;
    }
}

UserSelection CopySelection(const UserOrderContext& session) {
    UserSelection current;
    for (const auto& entry:session.view.selected)
        if (auto* entity=entry.second.Get()) current.try_emplace(entity,entity);
    return current;
}

bool Ready(const UserEntity* unit) {
    return unit && !unit->mBeingBuilt && !unit->mDead;
}

int Issued(lua_State* L) {                                                    // 0xc17ae0,0xc17b50
    auto* view=static_cast<StrategicView*>(LuaBindingContext(L));
    if (!view->Active()) return 0;
    UserSelection units;
    if (lua_istable(L,1)) {
        lua_getfield(L,1,"Units");
        if (lua_istable(L,-1)) {
            for (size_t i=1;i<=lua_objlen(L,-1);++i) {
                lua_rawgeti(L,-1,int(i));
                auto* unit=RequireScriptObject<UserUnit>(L,-1);
                units.try_emplace(unit,unit);
                lua_pop(L,1);
            }
        }
        lua_pop(L,1);
    }
    view->Issued(units);
    return 0;
}

int Enable(lua_State* L) {                                                    // 0xc17d50,0xc17df0
    static_cast<StrategicView*>(LuaBindingContext(L))->Enable(LuaArgument(L,1).ToBoolean());
    return 0;
}

const LuaBinding functions[]={
    {"UIIssuedCommand","UIIssuedCommand - Called when a command is given by to a set of units",
        ani_lua::Invoke<Issued>},                                             // 0xc17af0
    {"UIEnableStrategicView","UIShowStrategicView - Updates the visibility of strategic view.",
        ani_lua::Invoke<Enable>},                                             // 0xc17d90
};
} // namespace

StrategicViewLuaBindings::StrategicViewLuaBindings(LuaInitGroups& groups,StrategicView& view) {
    UserUnit::RegisterReflection();
    for (auto& entry:functions)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,entry,"<global>",nullptr,&view));
}

void StrategicView::Hide(StrategicLayer& layer) {
    if (!layer.visible) return;
    layer.visible=false;
    if (layer.notify && onHide) onHide(layer);
}

void StrategicView::HideBackground() {
    if (!background) return;
    Hide(*background);
    fading=false;
}

void StrategicView::SetActive(bool active) {
    if (!foreground) return;
    mActive=active;
    // An already hidden foreground leaves the other scene unchanged.
    if (!active && foreground->visible) {
        Hide(*foreground);
        if (background) Hide(*background);
    }
}

void StrategicView::Enable(bool enabled) {
    mRequested=enabled;
    if (session && enabled!=mActive) SetActive(enabled);
}

bool StrategicView::Eligible(const UserUnit& unit) const {
    if (!session || session->view.army>=session->armies.size() ||
        !UserWorldView(*session).MatchesArmy(unit)) return false;
    auto* army=session->armies[session->view.army];
    return army && army->mPersonality=="Human" &&
           !unit.HasCategory(session->rules,"ENGINEER") &&
           !unit.HasCategory(session->rules,"UPGRADEMODULE") &&
           !unit.HasCategory(session->rules,"STRUCTURE");
}

void StrategicClump::Prune() const { DropExpired(units); }

StrategicClump::StrategicClump(const StrategicClump& source) {
    source.Prune();
    *this=source;
}

StrategicClump& StrategicClump::operator=(const StrategicClump& source) {
    if (this!=&source) {
        // Existing slots copy the entire tree after releasing their old
        // links. Expired members still occupy keys until a live traversal.
        units.clear();
        units=source.units;
        id=source.id;
        builder=source.builder;
        visible=source.visible;
        highlighted=source.highlighted;
        screenX=source.screenX;
        screenY=source.screenY;
        hover=source.hover;
    }
    return *this;
}

bool StrategicClump::Contains(const UserUnit& unit) const {
    // The indexed lookup sees the stored identity until a traversal removes it.
    return units.count(&unit)!=0;
}

unsigned StrategicClump::ReadyCount() const {
    DropExpired(units);
    unsigned count=0;
    for (auto& item:units) count+=Ready(item.second.Get());
    return count;
}

bool StrategicClump::AllReadySelected(const UserSelection& selected) const {
    // Unlike Matches, the readiness check also succeeds if no unit is ready.
    DropExpired(units);
    for (auto& [key,link]:units) {
        if (!Ready(link.Get())) continue;
        auto it=selected.find(key);
        if (it==selected.end() || !it->second.Get()) return false;
    }
    return true;
}

bool StrategicClump::Matches(const UserSelection& incoming,bool exact) const {
    DropExpired(units);
    if (exact) {
        std::size_t live=0;
        for (auto& entry:incoming) live+=entry.second.Get()!=nullptr;
        if (units.size()!=live) return false;
    }
    bool matched=false;
    for (auto& [key,link]:units) {
        if (!Ready(link.Get())) continue;
        auto it=incoming.find(key);                                           // 0xa2aff0
        if (it==incoming.end() || !it->second.Get()) return false;
        matched=true;
    }
    return matched;
}

void StrategicView::Notify(Change kind,const StrategicClump& group) const {
    if (onChange) onChange(kind,group);
}

void StrategicView::Add(StrategicClump& group,UserUnit& unit) {
    group.units.try_emplace(&unit,&unit);
    Notify(Change::Count,group);
}

void StrategicView::Merge(StrategicClump& group,const UserSelection& units) {
    group.units.insert(units.begin(),units.end());                             // 0xc18950
    Notify(Change::Count,group);
}

bool StrategicView::Remove(StrategicClump& group,const UserUnit& unit) {
    group.units.erase(&unit);
    DropExpired(group.units);
    if (group.units.empty()) {
        Notify(Change::Destroy,group);
        return false;
    }
    Notify(Change::Count,group);
    return true;
}

void StrategicView::Split(const UserUnit& unit) {
    for (auto it=mClumps.begin();it!=mClumps.end();) {
        if (it->Contains(unit) && !Remove(*it,unit))
            it=EraseStrategicClumps(mClumps,it,it+1);                          // 0xc17fc0
        else ++it;
    }
}

void StrategicView::Issued(UserSelection& incoming) {
    DropExpired(incoming);
    for (auto& group:mClumps) {
        if (!group.builder && group.Matches(incoming,true)) {
            Merge(group,incoming);
            return;
        }
    }
    // A new command splits each unit from all previous clumps before
    // excluding ineligible units from the replacement.
    for (auto it=incoming.begin();it!=incoming.end();) {
        auto* unit=dynamic_cast<UserUnit*>(it->second.Get());
        if (unit) Split(*unit);
        if (!unit || !Eligible(*unit)) it=incoming.erase(it);
        else ++it;
    }
    if (incoming.empty()) return;
    StrategicClump group{{},mNext++};
    Notify(Change::Create,group);
    Merge(group,incoming);
    group.visible=showClumps;
    Notify(Change::Visibility,group);
    InsertStrategicClump(mClumps,mClumps.size(),group);                       // 0xc17f60
}

void StrategicView::Highlight(StrategicClump& group,bool enabled) {
    group.highlighted=enabled;
    Notify(enabled?Change::Highlight:Change::Unhighlight,group);
}

void StrategicView::SelectGroup(StrategicClump& group,bool additive,bool gamepad) {
    auto next=additive?CopySelection(*session):UserSelection{};
    DropExpired(group.units);
    for (auto& entry:group.units) {
        auto* u=dynamic_cast<UserUnit*>(entry.second.Get());
        if (u && u->IsSelectable(session->rules)) next.try_emplace(u,u);
    }
    session->Select(next);
    if (gamepad) Highlight(group,true);
}

void StrategicView::DeselectGroup(StrategicClump& group,bool gamepad) {
    auto next=CopySelection(*session);
    DropExpired(group.units);
    for (auto& entry:group.units) next.erase(entry.first);
    session->Select(next);
    if (gamepad) Highlight(group,false);
}

void StrategicView::Select(unsigned id,bool additive,bool gamepad) {
    if (!session) return;
    // Each clump submits its own selection in vector order, including
    // unchanged sets. Selection listeners observe those intermediate sets.
    for (auto& group:mClumps) {
        if (group.id==id) SelectGroup(group,additive,gamepad);
        else if (!additive) DeselectGroup(group,gamepad);
    }
}

void StrategicView::Deselect(unsigned id,bool gamepad) {
    if (!session) return;
    for (auto& group:mClumps)
        if (group.id==id) DeselectGroup(group,gamepad);
}

StrategicClump* StrategicView::Find(unsigned id) {
    for (auto& group:mClumps)
        if (group.id==id) return &group;
    return nullptr;
}

const StrategicClump* StrategicView::Nearest(int x,int y) const {
    const StrategicClump* nearest=nullptr;
    int best=std::numeric_limits<int>::max();
    for (auto& group:mClumps) {
        float dx=float(group.screenX)-float(x),dy=float(group.screenY)-float(y);
        // The hit test truncates before comparing, keeping the first group
        // on ties. Visibility is tested separately for viewport selection.
        double distance=double(draw::Sqrt(dx*dx+dy*dy));
        if (distance>=0x1p31) continue;
        int pixels=int(distance);
        if (pixels<best && pixels<=StrategicSettings::stretchCursorClumpRange) {
            nearest=&group;
            best=pixels;
        }
    }
    return nearest;
}

void StrategicView::SelectVisible(int width,int height,bool gamepad) {
    if (!session) return;
    bool additive=false;
    for (auto& group:mClumps) {
        if (!group.visible || group.screenX<0 || group.screenX>width ||
            group.screenY<0 || group.screenY>height) continue;
        SelectGroup(group,additive,gamepad);
        additive=true;
    }
}

void StrategicView::ClearHover() {
    for (auto& group:mClumps) {
        if (!group.hover) continue;
        group.hover=0;
        Notify(Change::Refresh,group);
    }
}

bool StrategicView::HandleClick(unsigned id,const MauiEvent& event,bool gamepad,
                                const TriggerSample& trigger) {
    bool add=(event.modifiers&1)!=0;
    // With Shift up, the first poll tests controller availability. The
    // second reads the current trigger byte (+0x1b in the original).
    if (!add && trigger && trigger().has_value()) add=trigger().value_or(0)>200;
    Select(id,add,gamepad);
    return true;
}

void StrategicView::UpdateHighlights(const UserSelection& selection,bool gamepad) {
    for (auto& group:mClumps) {
        bool match=group.Matches(selection,false);
        if (gamepad || !match || !group.highlighted) Highlight(group,gamepad && match);
    }
}

void StrategicView::Created(UserUnit& unit) {
    if (!Eligible(unit)) return;
    auto* builder=unit.mBuilder.Get();                                          // 0xaae230
    if (!builder) return;
    for (auto& group:mClumps) {
        if (group.builder==builder) {
            Add(group,unit);
            return;
        }
    }
    StrategicClump group{{},mNext++};
    Notify(Change::Create,group);
    group.builder=builder;
    Add(group,unit);
    InsertStrategicClump(mClumps,mClumps.size(),group);
}

void StrategicView::Removed(UserUnit& unit) {
    if (Eligible(unit)) Split(unit);
}
} // namespace Moho
