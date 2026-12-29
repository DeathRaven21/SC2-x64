#include "ConstructionController.h"
#include "ConstructionCargo.h"
#include "ConstructionBar.h"
#include "UnitBlueprint.h"
#include "UserCommandMode.h"
#include "UserFrame.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
template<class Visit>
void Passengers(const UserOrderContext& client,const STIAttachments& attachments,Visit visit) {
    for (const auto& item:attachments) {
        auto found=client.entities.find(item.mEntity.value);
        if (found==client.entities.end()) continue;
        auto* unit=dynamic_cast<UserUnit*>(found->second);
        if (!unit || unit->mDead || unit->mBeingBuilt || !unit->mBlueprint) continue;
        auto* bp=unit->mBlueprint->AsUnit();
        if (!bp) continue;
        visit(*bp,unit);
    }
}
} // namespace

void ConstructionController::RefreshCargo(const UserOrderContext& client,const STIAttachments& attachments) {
    cargo.clear();
    Passengers(client,attachments,[&](const RUnitBlueprint& bp,UserUnit* unit) {
        auto& group=cargo[bp.mBlueprintId];
        ++group.count;
        group.passengers.try_emplace(unit,unit);
    });
}

namespace construction {
// 0xbd371b..0xbd40cd. Attachments are replicated entity IDs. Count each
// occurrence for the label, but keep one weak selection link per passenger.
std::vector<CargoGroup> Cargo(const UserOrderContext& client,const STIAttachments& attachments,
                              unsigned offset) {
    std::map<std::string,CargoGroup> byName;
    Passengers(client,attachments,[&](RUnitBlueprint& bp,UserUnit* unit) {
        auto& group=byName[bp.mBlueprintId];
        group.blueprint=&bp;
        ++group.count;
        group.passengers.try_emplace(unit,unit);
    });
    std::vector<CargoGroup> result;
    for (auto& entry:byName) {
        if (offset) { --offset; continue; }
        result.push_back(std::move(entry.second));
        if (result.size()==10) break;
    }
    return result;
}

bool CargoGroup::Marked(const WorldOrderServices& view) const {
    // 0xbd3fb6 writes the mark for each member in set order. The last
    // member wins on a partial selection. The click uses a different test.
    return !passengers.empty() && view.cargo.count(passengers.rbegin()->first)!=0;
}

void SelectPassenger(lua_State* L,WorldOrderServices& view,UserEntity* unit) {
    // 0xa8cb40 starts a fresh transport order before inserting each member.
    UserCommandMode mode;
    mode.name="order";
    if (L) {
        lua_newtable(L);
        lua_pushliteral(L,"RULEUCC_Transport");
        lua_setfield(L,-2,"name");
        mode.data=LuaObject(L,-1);
        lua_pop(L,1);
    }
    StartUserCommandMode(L,mode);
    view.cargo.try_emplace(unit,unit);
}

static bool HasPassengers(UserSelection& cargo) {
    while (!cargo.empty() && !cargo.begin()->second.Get())
        cargo.erase(cargo.begin());                                           // 0x74d300
    return !cargo.empty();
}

void RemovePassenger(lua_State* L,WorldOrderServices& view,UserEntity* unit) {
    view.cargo.erase(unit);
    if (!HasPassengers(view.cargo)) EndUserCommandMode(L);
}

void ClearPassengers(lua_State* L,WorldOrderServices& view) {
    if (!HasPassengers(view.cargo)) return;
    view.cargo.clear();
    EndUserCommandMode(L);
}

bool ToggleCargo(UserOrderContext& client,WorldOrderServices& view,const UserUnit& carrier,
                 const CargoGroup& group) {
    if (!carrier.HasCategory(client.rules,"TRANSPORTATION") || group.passengers.empty()) return false;
    bool clear=std::any_of(group.passengers.begin(),group.passengers.end(),
                           [&](const auto& p){ return view.cargo.count(p.first)!=0; });
    for (const auto& member:group.passengers) {
        auto* unit=member.second.Get();
        if (!unit) continue;
        if (clear) RemovePassenger(client.view.lua,view,unit);
        else SelectPassenger(client.view.lua,view,unit);
    }
    return true;
}
} // namespace construction

bool ConstructionBar::ActivateCargo(UserOrderContext& client,const Action& action,
                                    const UserFrameReceiver& receiver,WorldOrderServices& view) {
    if (action.kind!=Kind::SelectCargo || !action.index || action.index>slots.size() ||
        !selected || tabs[selected-1]!=ConstructionTab::Storage) return false;
    auto units=construction::Builders(client);
    if (units.size()!=1 || units.front()->mId.value!=builder) return false;
    auto& entries=receiver.Entries();
    auto it=entries.find(builder);
    if (it==entries.end() || it->second.object.get()!=units.front()) return false;
    auto groups=construction::Cargo(client,it->second.data.mAttachments,offset);
    if (action.index>groups.size()) return false;
    const auto& group=groups[action.index-1];
    if (group.blueprint!=action.blueprint ||
        !construction::ToggleCargo(client,view,*units.front(),group)) return false;
    storageRefreshed=true;
    return true;
}
} // namespace Moho::ui
