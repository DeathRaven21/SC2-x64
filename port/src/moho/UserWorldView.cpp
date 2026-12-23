#include "UserWorldView.h"
#include "UserSelectionInsert.h"
#include "UserCommandMode.h"
#include "LuaTable.h"
#include "ScriptObjectCast.h"
extern "C" {
#include <lua.h>
}
#include "CommandLine.h"
#include "EntityBlueprint.h"
#include "STIMap.h"
#include "UnitBlueprint.h"
#include <stdexcept>

namespace Moho {
EUnitCommandType CommandForAction(ERuleBPUnitCommandCaps action) {
    switch (action) {
    case RULEUCC_Move: return UNITCOMMAND_Move;
    case RULEUCC_Stop: return UNITCOMMAND_Stop;
    case RULEUCC_Attack: return UNITCOMMAND_Attack;
    case RULEUCC_Guard: return UNITCOMMAND_Guard;
    case RULEUCC_Patrol: return UNITCOMMAND_Patrol;
    case RULEUCC_Repair: return UNITCOMMAND_Repair;
    case RULEUCC_Capture: return UNITCOMMAND_Capture;
    case RULEUCC_Transport: return UNITCOMMAND_TransportUnloadUnits;
    case RULEUCC_CallTransport: return UNITCOMMAND_TransportLoadUnits;
    case RULEUCC_Nuke: return UNITCOMMAND_Nuke;
    case RULEUCC_EMP: return UNITCOMMAND_EMP;
    case RULEUCC_Teleport: return UNITCOMMAND_Teleport;
    case RULEUCC_Ferry: return UNITCOMMAND_Ferry;
    case RULEUCC_SiloBuildAntiNuke: return UNITCOMMAND_BuildSiloAntiNuke;
    case RULEUCC_SiloBuildRedirectNuke: return UNITCOMMAND_BuildSiloRedirectNuke;
    case RULEUCC_SiloBuildNuke: return UNITCOMMAND_BuildSiloNuke;
    case RULEUCC_SiloBuildEMP: return UNITCOMMAND_BuildSiloEMP;
    case RULEUCC_Sacrifice: return UNITCOMMAND_Sacrifice;
    case RULEUCC_Pause: return UNITCOMMAND_Pause;
    case RULEUCC_Dive: return UNITCOMMAND_Dive;
    case RULEUCC_Reclaim: return UNITCOMMAND_Reclaim;
    case RULEUCC_Dock: return UNITCOMMAND_Dock;
    case RULEUCC_Jump: return UNITCOMMAND_Jump;
    case RULEUCC_Escort: return UNITCOMMAND_Escort;
    case RULEUCC_Resurrect: return UNITCOMMAND_Resurrect;
    case RULEUCC_OpenVendor: return UNITCOMMAND_OpenVendor;
    case RULEUCC_Ability: return UNITCOMMAND_Ability;
    default: return UNITCOMMAND_None;
    }
}

namespace {
using Vec=gpg::Vector3;
enum class Cue { Move,Error,Attack,Guard,Reclaim };
void Sound(const WorldOrderServices& s,Cue cue) {
    if (!s.sound) return;
    static const char* const controller[]{
        "SC2/UI/Controller/snd_UI_controler_Mouse_Click_move",
        "SC2/UI/Controller/snd_UI_controler_Click_error",
        "SC2/UI/Controller/snd_UI_controler_Mouse_Click_attack",
        "SC2/UI/Controller/snd_UI_controller_Click_guard",
        "SC2/UI/Controller/snd_UI_HUD_controller_Click_Reclaim"
    };
    static const char* const mouse[]{
        "SC2/SC2/Interface/HUD/snd_UI_HUD_Mouse_Click_move",
        "SC2/SC2/Interface/HUD/snd_UI_HUD_Mouse_Click_error",
        "SC2/SC2/Interface/HUD/snd_UI_HUD_Mouse_Click_attack",
        "SC2/SC2/Interface/HUD/snd_UI_HUD_Mouse_Click_guard",
        "SC2/SC2/Interface/HUD/snd_UI_HUD_Mouse_Click_Reclaim"
    };
    s.sound((s.controller?controller:mouse)[unsigned(cue)]);
}

bool Reversed(const WorldOrderServices& s) {
    return s.options && s.options->Find("/reverserightclickmode");
}

SSTITarget Point(Vec position) {
    return {STITARGET_Position,{0xf0000000u},position};
}
SSTITarget Target(UserEntity& entity) { return {STITARGET_Entity,entity.mId,{}}; }

Vec Surface(const STIMap* map,Vec position) {                                  // 0x6df6f0
    if (!map) throw std::logic_error("world order requires a terrain map");
    position.y=map->SurfaceHeight(position.x,position.z);
    return position;
}

void SendScript(UserOrderContext& orders,UserSelection& selected,SUnitCommand& order,bool clear) {
    auto reply=VerifyScriptCommand(orders,selected,order,clear);
    if (!LuaIsTable(reply)) return;
    auto* L=reply.State();
    struct Stack {
        lua_State* state;
        int top=lua_gettop(state);
        ~Stack() { lua_settop(state,top); }
    } stack{L};
    bool ability=order.mType==UNITCOMMAND_Ability;
    auto gate=LuaRawField(reply,ability?"AbilityId":"UserValidated");
    if (!gate.Push() || !lua_toboolean(L,-1)) return;
    lua_pop(L,1);
    order.mData=reply;
    if (ability) return orders.Issue(selected,order,clear,false);

    // The script can authorize units outside the current selection. Preserve
    // table iteration order and omit the local object list from the payload.
    UserOrderContext::Units units;
    for (LuaTableIterator it(LuaRawField(reply,"AuthorizedUnits"));it;++it) {
        if (!it.Value().Push()) continue;
        units.push_back(RequireScriptObject<UserUnit>(L,-1));
        lua_pop(L,1);
    }
    if (reply.Push()) {
        lua_pushnil(L);
        lua_setfield(L,-2,"AuthorizedUnits");
        lua_pop(L,1);
    }
    orders.Issue(units,order,clear,false);
}
} // namespace

void UserWorldView::Move(UserSelection& selected,const WorldOrderEvent& event,
                         const WorldOrderServices& s,bool clear) {             // 0xc246f9
    if (!selected.empty())
        Sound(s,s.controller || (s.hasWorldView && CanMove()) ? Cue::Move : Cue::Error);
    UserSelection rally,mobile;
    SplitRally(selected,rally,mobile);
    FilterConnected(mobile);
    const bool aggressive=event.modifiers&4;
    auto ordinary=aggressive?UNITCOMMAND_AggressiveMove:UNITCOMMAND_Move;
    auto formed=aggressive?UNITCOMMAND_FormAggressiveMove:UNITCOMMAND_FormMove;
    bool reverse=Reversed(s);
    if (!mobile.empty()) {
        if (mobile.size()>1 && ((event.modifiers&2) || (s.dragging && s.spacing==0)))
            reverse=!reverse;
        SUnitCommand order(reverse?ordinary:formed);
        order.SetFormation(s.formationId,s.orientation,s.scale);
        order.mTarget=Point(event.position);
        if ((event.commandId>>24)!=255) {
            auto* clicked=mOrders.commands.Find(event.commandId);
            if (CanPatrol(selected,clicked)) {
                ConvertToPatrol(selected,*clicked);
                if (!s.controller) {
                    auto p=event.feedback;
                    auto* text="<LOC Engine0012>Patrol Initiated to location!";
                    if (s.message) s.message(p,text,0xff00ff00u,3.f,true);
                    else StartUserCursorText(mOrders.view.lua,p.x,p.y,text,0xff00ff00u,3.f,true);
                }
                return;
            }
        }
        mOrders.Issue(mobile,order,clear,false);
    }
    if (!rally.empty()) {
        SUnitCommand order(ordinary);
        order.mTarget=Point(event.position);
        mOrders.IssueFactory(rally,order,clear);
    }
}

void UserWorldView::Patrol(UserSelection& selected,const WorldOrderEvent& event,
                           const WorldOrderServices& s,bool clear) {           // 0xc2551c
    Sound(s,Cue::Move);
    UserSelection rally,mobile;
    SplitRally(selected,rally,mobile);
    FilterConnected(mobile);
    SUnitCommand order(mobile.size()>1?UNITCOMMAND_FormPatrol:UNITCOMMAND_Patrol);
    // Both starts use the unsplit selection. The second pass can already
    // see the pending patrol on the first group's queue.
    for (bool factory:{false,true}) {
        auto& group=factory?rally:mobile;
        if (group.empty()) continue;
        auto issue=[&](Vec position,bool reset) {
            order.mTarget=Point(position);
            if (factory) mOrders.IssueFactory(group,order,reset);
            else mOrders.Issue(group,order,reset,false);
        };
        Vec start{};
        bool continuing=PatrolStart(selected,start,clear);
        if (!continuing) issue(Surface(s.map,start),clear);
        issue(event.position,continuing && clear);
    }
}

void UserWorldView::Ferry(UserSelection& selected,const WorldOrderEvent& event,
                          const WorldOrderServices& s,bool clear) {            // 0xc26356
    Sound(s,Cue::Move);
    UserSelection air,land;
    SplitTransport(selected,air,land);
    if (air.empty()) return;
    SUnitCommand order(UNITCOMMAND_Ferry);
    Vec start{};
    if (!FerryStart(air,start)) {
        order.mTarget=Point(Surface(s.map,start));
        mOrders.Issue(air,order,clear,false);
        clear=false;
    }
    order.mTarget=Point(event.position);
    mOrders.Issue(air,order,clear,false);
}

void UserWorldView::Attack(UserSelection& selected,const WorldOrderEvent& event,
                           const WorldOrderServices& s,bool clear,UserEntity* target,
                           bool replaceLast) {                                // 0xc24ada
    if (replaceLast) mOrders.RemoveLast(selected);
    const bool reverse=Reversed(s);
    bool allowed=false;
    for (auto& entry:selected) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (unit && CanAttack(*unit,target,!target)) {
            allowed=true;
            break;
        }
    }
    if (!allowed) {
        Sound(s,Cue::Error);
        return;
    }
    auto issue=[&](UserSelection& group,EUnitCommandType ordinary,EUnitCommandType formed) {
        if (group.empty()) return;
        bool form=group.size()>1 && (!reverse || (event.modifiers&2));
        SUnitCommand order(form?formed:ordinary);
        order.SetFormation(s.formationId,s.orientation,s.scale);
        order.mTarget=target?Target(*target):Point(event.position);
        mOrders.Issue(group,order,clear,false);
    };
    if (target) issue(selected,UNITCOMMAND_Attack,UNITCOMMAND_FormAttack);
    else {
        UserSelection mobile,other;
        SplitFireState(selected,mobile,other);
        issue(mobile,UNITCOMMAND_AggressiveMove,UNITCOMMAND_FormAggressiveMove);
        if (!other.empty()) {
            SUnitCommand order(UNITCOMMAND_Attack);
            order.mTarget=Point(event.position);
            mOrders.Issue(other,order,clear,false);
        }
    }
    Sound(s,Cue::Attack);
}

void WorldOrderServices::ResetFormation() {                                    // 0xa36830
    formationUnits.clear();                                                   // 0xa36a50
    dragging=false;
    anchorMode=2;
    anchor=extent=direction={};
    formationCount=0;
    orientation={0,0,0,1};
    scale=1.f;
    spacing=.5f;
    distance=0.f;
}

void WorldOrderServices::SetFormationDragging(UserSelection& units,bool enabled) {
    if (enabled) {
        // The begin iterator only prunes expired leading entries.
        while (!units.empty() && !units.begin()->second.Get()) units.erase(units.begin());
        if (!units.empty()) {
            dragging=true;
            return;
        }
    }
    ResetFormation();
}

WorldOrderServices::Composition WorldOrderServices::FormationComposition(UserSelection& units) {
    bool air=false,other=false;
    for (auto it=units.begin();it!=units.end();) {
        auto* entity=it->second.Get();
        if (!entity) {
            it=units.erase(it);
            continue;
        }
        auto* unit=dynamic_cast<UserUnit*>(entity);
        if (unit && unit->mUnitVariable.mMovement==RULEUMT_Air) air=true;
        else other=true;
        ++it;
    }
    if (!air) return Composition::NoAir;
    return other?Composition::Mixed:Composition::AllAir;
}

void UserWorldView::Guard(UserSelection& selected,const WorldOrderEvent& event,
                          WorldOrderServices& s,bool clear,UserEntity* target) { // 0xc24ff0
    Sound(s,Cue::Guard);
    SUnitCommand order(UNITCOMMAND_Guard);
    if (auto* unit=dynamic_cast<UserUnit*>(target)) {
        order.mTarget=Target(*unit);
        if (!unit->HasCategory(mOrders.rules,"STRUCTURE"))
            return mOrders.Issue(selected,order,clear,false);
        UserSelection other,rebuilders;
        SplitRebuilders(selected,other,rebuilders);
        // Structure guards issue two packets, including empty subgroups.
        order.mBlueprint=unit->mBlueprint;
        mOrders.Issue(other,order,clear,false);
        order.mTarget=Point(unit->mPosition);
        return mOrders.Issue(rebuilders,order,clear,false);
    }
    UserSelection mobile;
    for (const auto& item:selected)
        if (auto* u=item.second.Get();u && u->mBlueprint && u->mBlueprint->Query10())
            InsertUserSelection(mobile,u,u);
    if (mobile.empty()) return;
    order.mTarget=Point(event.position);
    bool formed=mobile.size()>1;
    if (formed) order.SetFormation(s.formationId,s.orientation,s.scale);
    mOrders.Issue(mobile,order,clear,false);
    if (formed) s.ResetFormation();
}

void UserWorldView::Transport(UserSelection& selected,const WorldOrderEvent& event,
                              WorldOrderServices& s,bool clear,UserEntity* target) {       // 0xc25a6c
    Sound(s,Cue::Move);
    SUnitCommand order(UNITCOMMAND_TransportUnloadUnits);
    if (target) {
        order.mTarget=Target(*target);
        if (target->HasCategory(mOrders.rules,"TELEPORTBEACON") && HasTeleportation(selected))
            return mOrders.Issue(selected,order,clear,false);
        auto* unit=dynamic_cast<UserUnit*>(target);
        if (unit && (unit->mUnitVariable.mAttributes.mCommandCaps&RULEUCC_CallTransport)) {
            order.mType=UNITCOMMAND_TransportReverseLoadUnits;
            return mOrders.Issue(selected,order,clear,false);
        }
    }
    order.mTarget=Point(event.position);
    // At 0xc25caa the selection copy (0xa8caf0) prunes expired links
    // before testing for passengers. A dead unit can still have a link.
    for (auto it=s.cargo.begin();it!=s.cargo.end();) {
        if (it->second.Get()) ++it;
        else it=s.cargo.erase(it);
    }
    if (!s.cargo.empty()) {
        UserSelection combined(selected);
        bool pods=true;
        for (const auto& item:s.cargo) {
            auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
            if (!unit || unit->mDead) continue;
            combined.try_emplace(unit,unit);
            if (!unit->HasCategory(mOrders.rules,"POD")) pods=false;
        }
        order.mType=pods?UNITCOMMAND_Move:UNITCOMMAND_TransportUnloadSpecificUnits;
        mOrders.Issue(combined,order,clear,false);
    } else {
        UserSelection air,land;
        SplitTransport(selected,air,land);
        if (!air.empty() && !land.empty()) {
            for (const auto& item:air)
                if (auto* unit=dynamic_cast<UserUnit*>(item.second.Get());unit && !unit->mDead)
                    land.try_emplace(unit,unit);
            order.mType=UNITCOMMAND_AssistMove;
            mOrders.Issue(land,order,clear,false);
        } else mOrders.Issue(selected,order,clear,false);
    }
    mOrders.Select(selected);
}

bool UserWorldView::MatchesArmy(const UserEntity& target) const {
    // The view constructor at 0xaab311 selects an army by the entity ID.
    // 0xff is the explicit no-army marker. Unknown slots are not aliases.
    auto index=(target.mId.value>>20)&255u;
    const auto current=mOrders.view.army;
    if (target.mId.value==0xf0000000u) return false;
    if (index==255) return int(current)<0;
    return index<mOrders.armies.size() && current<mOrders.armies.size() &&
           mOrders.armies[index] && mOrders.armies[index]==mOrders.armies[current];
}

void UserWorldView::CallTransport(UserSelection& selected,bool clear,UserEntity& target) {
    bool same=MatchesArmy(target);
    bool stage=target.HasCategory(mOrders.rules,"AIRSTAGINGPLATFORM");
    bool carrier=target.HasCategory(mOrders.rules,"CARRIER");
    bool ferry=target.HasCategory(mOrders.rules,"FERRYBEACON");
    bool teleport=target.HasCategory(mOrders.rules,"TELEPORTATION");
    bool include=carrier || (teleport && same) || (!stage && !ferry && !teleport);
    SUnitCommand order(UNITCOMMAND_TransportLoadUnits);
    order.mTarget=Target(target);
    UserSelection rally,other;
    SplitRally(selected,rally,other);
    if (!other.empty()) {
        if (include) other.try_emplace(&target,&target);
        mOrders.Issue(other,order,clear,false);
    }
    if (!rally.empty()) {
        if (include) rally.try_emplace(&target,&target);
        mOrders.IssueFactory(rally,order,clear);
    }
}

void UserWorldView::Dispatch(const WorldOrderEvent& event,WorldOrderServices& s,
                             bool replaceLast) {
    auto selected=mOrders.Selected();
    const bool clear=!(event.modifiers&0x201);
    UserEntity* target=event.target.Get();
    if (target && target->mHidden) target=nullptr;
    if (event.kind==WorldOrderEvent::End || event.kind==WorldOrderEvent::Cancel) {
        if (mOrders.endCommandMode) mOrders.endCommandMode();
        else EndUserCommandMode(mOrders.view.lua);
        return;
    }
    if (event.kind==WorldOrderEvent::Build) {
        if (s.checkPlacement) {
            auto* bp=event.blueprint?event.blueprint->AsUnit():nullptr;
            if (!bp || !s.map) return;
            SCoordsVec2 point{event.position.x,event.position.z};
            BuildSite site{};
            if (!WithinBuildRange(*s.map,*bp,point) || !CanBuild(s,*bp,point,site)) {
                if (auto* command=OrderAt(selected,event.position,*bp))
                    mOrders.DecreaseCount(*command,1);
                return;
            }
        }
        // The placement callback can issue the actual order through Lua.
        mOrders.NotifyIssued(selected,SUnitCommand{},clear);
        return;
    }
    if (event.kind!=WorldOrderEvent::Command) return;
    SUnitCommand order(CommandForAction(event.action));
    order.mTarget=Point(event.position);
    switch (event.action) {
    case RULEUCC_Invalid: return;
    case RULEUCC_Move: return Move(selected,event,s,clear);
    case RULEUCC_Patrol: return Patrol(selected,event,s,clear);
    case RULEUCC_Ferry: return Ferry(selected,event,s,clear);
    case RULEUCC_Jump: {
        UserSelection rally,mobile;
        SplitRally(selected,rally,mobile);
        return mOrders.Issue(mobile,order,clear,false);
    }
    case RULEUCC_Nuke:
    case RULEUCC_EMP:
    case RULEUCC_Repair:
    case RULEUCC_Capture:
        Sound(s,event.action==RULEUCC_Repair || event.action==RULEUCC_Capture ?
                Cue::Reclaim : Cue::Attack);
        if (target) order.mTarget=Target(*target);
        break;
    case RULEUCC_Sacrifice:
    case RULEUCC_Dock:
        if (!target) return;
        order.mTarget=Target(*target);
        break;
    case RULEUCC_Attack: return Attack(selected,event,s,clear,target,replaceLast);
    case RULEUCC_Guard: return Guard(selected,event,s,clear,target);
    case RULEUCC_Reclaim:
        Sound(s,Cue::Reclaim);
        if (target) {
            if (!target->HasCategory(mOrders.rules,"RECLAIMABLE") && !target->mBeingBuilt) return;
            order.mTarget=Target(*target);
        }
        break;
    case RULEUCC_Transport: return Transport(selected,event,s,clear,target);
    case RULEUCC_CallTransport:
        if (target) CallTransport(selected,clear,*target);
        return;
    case RULEUCC_Script:
    case RULEUCC_Ability:
        order.mType=event.action==RULEUCC_Ability?UNITCOMMAND_Ability:UNITCOMMAND_Script;
        if (target) order.mTarget=Target(*target);
        return SendScript(mOrders,selected,order,clear);
    default: break;
    }
    mOrders.Issue(selected,order,clear,false);
}
} // namespace Moho
