#include "SimOrderLua.h"
#include "Sim.h"
#include "GameRules.h"
#include "STIMap.h"
#include "AiBuilder.h"
#include "AiAttacker.h"
#include "CommandQueue.h"
#include "CommandControl.h"
#include "IssueImmediate.h"
#include "gpg/Str.h"
#include "CategoryLua.h"
#include "EntityAttach.h"
#include "UnitBlueprint.h"
#include "CommandCosts.h"
#include "DrawMath.h"
#include "AniLuaInternal.h"
#include "CUnitCommand.h"
#include "EntityLua.h"
#include "IssueCommand.h"
#include "SimLuaContext.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "Unit.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
void InsertCoordinatedCommand(std::vector<CUnitCommand*>& v,std::size_t index,CUnitCommand* command) {
    // The x86 array grows from its capacity and is capped at UINT_MAX/4.
    // Snapshot the incoming pointer before reserve can move its source.
    constexpr std::size_t limit=0x3fffffffu;
    if (index>v.size()) throw std::out_of_range("command index");
    if (v.size()>=limit) throw std::length_error("vector<T> too long");
    if (v.size()==v.capacity()) {
        const auto growth=v.capacity()+v.capacity()/2;
        v.reserve(growth<=limit?std::max(growth,v.size()+1):v.size()+1);
    }
    v.insert(v.begin()+index,command);
}

namespace {
using ani_lua::Invoke;

CommandUnits ReadUnits(lua_State* L,int slot) {                               // 0x7fc330
    CommandUnits selected;
    const int count=int(LuaArgument(L,slot).Length());
    if (count && !lua_istable(L,slot)) throw LuaRuntimeError("Expected a table");
    for (int i=0;i<count;++i) {
        lua_rawgeti(L,slot,i+1);
        Unit* unit=Unit::RequireLiveOrExpired(L,-1);
        lua_pop(L,1);
        if (unit && !unit->IsDead()) selected.Insert(unit);
    }
    return selected;
}

bool Select(const CommandUnits& source,CommandUnits& out,unsigned mask) {       // 0x7fc130
    constexpr unsigned movement=RULEUCC_Move|RULEUCC_Guard|RULEUCC_Patrol|RULEUCC_Ferry;
    for (auto* entity:source.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (!(unit->GetAttributes().mCommandCaps&mask)) continue;
        if ((mask&movement) && unit->mBuilder && unit->mBuilder->IsEnabled() && !unit->HasUnitMotion())
            continue;
        out.Insert(unit);
    }
    return !out.mMembers.empty();
}

SCommandTarget ReadTarget(lua_State* L,int slot) {                             // 0x7fc4b0
    if (lua_isnoneornil(L,slot)) return {};
    if (auto* entity=OptionalEntity(L,slot)) return SCommandTarget(entity);
    if (!lua_istable(L,slot) || LuaArgument(L,slot).Length()!=3) return {};
    // The original fetches Z, Y and X on the active stack in that order.
    for (int i=3;i>0;--i) lua_rawgeti(L,slot,i);
    gpg::Vector3 p{LuaArgument(L,-1).ToNumber(),LuaArgument(L,-2).ToNumber(),
                   LuaArgument(L,-3).ToNumber()};
    lua_pop(L,3);
    return SCommandTarget(p);
}

CUnitCommand* Issue(lua_State* L,EUnitCommandType type,const CommandUnits& units,
                    const SSTITarget& target) {
    SUnitCommand order(type);
    order.mTarget=target;
    return UNIT_IssueCommand(RequireLuaSimulation(L),order,units,false,UNIT_CanIssueCommand);
}

int ReturnCommand(lua_State* L,CUnitCommand* command) {
    if (!command || !command->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}

template<bool FromFactory> int Move(lua_State* L) {                            // 0x800280, 0x8004f0
    CommandUnits units;
    CUnitCommand* command=nullptr;
    if (Select(ReadUnits(L,1),units,RULEUCC_Move))
        command=Issue(L,UNITCOMMAND_Move,units,ReadTarget(L,2).Snapshot());
    if (FromFactory && command) command->mUnknown14A=true;
    return ReturnCommand(L,command);
}

template<EUnitCommandType Type,unsigned Mask> int TargetFirst(lua_State* L) {
    const auto target=ReadTarget(L,2).Snapshot();
    CommandUnits units;
    CUnitCommand* command=nullptr;
    if (Select(ReadUnits(L,1),units,Mask)) command=Issue(L,Type,units,target);
    if constexpr (Type==UNITCOMMAND_AggressiveMove) return ReturnCommand(L,command);
    return 0;
}

template<EUnitCommandType Type,unsigned Mask> int UnitsFirst(lua_State* L) {
    CommandUnits units;
    if (Select(ReadUnits(L,1),units,Mask)) {
        auto target=ReadTarget(L,2);
        Issue(L,Type,units,target.Snapshot());
    }
    return 0;
}

int Attack(lua_State* L) {                                                    // 0x8011a0
    CommandUnits units;
    if (Select(ReadUnits(L,1),units,RULEUCC_Attack)) {
        auto target=ReadTarget(L,2);
        if (target.mType!=STITARGET_None)
            return ReturnCommand(L,Issue(L,UNITCOMMAND_Attack,units,target.Snapshot()));
    }
    return ReturnCommand(L,nullptr);
}

int IsCommand(lua_State* L) {                                                 // 0x7f5040
    auto* command=RequireScriptObject<CUnitCommand>(L,1,true);
    auto* name=LuaArgument(L,2).ToString();
    if (!name) throw LuaRuntimeError("expected string");
    EUnitCommandType type=UNITCOMMAND_None;
    LuaSetEnum(L,gpg::REF_Make(&type),name);
    lua_pushboolean(L,command && command->mVariable.mType==type);
    return 1;
}

int GetTargetUnit(lua_State* L) {                                             // 0x7f51d0
    auto* command=RequireScriptObject<CUnitCommand>(L,1);
    auto* entity=command->mTarget.mEntity.Get();
    auto* unit=entity ? entity->AsUnit() : nullptr;
    if (!unit || !unit->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}

int GetTargetPosition(lua_State* L) {                                         // 0x7f5390
    auto* command=RequireScriptObject<CUnitCommand>(L,1);
    // The simulation reads the stored target coordinates at +0xa4, even
    // when the live target is a moving entity.
    SCR_VectorObject(L,command->mVariable.mTarget.mPosition).PushArgument(L);
    return 1;
}

int IsCommandDone(lua_State* L) {                                             // 0x7ff7e0
    auto* command=RequireScriptObject<CUnitCommand>(L,1,true);                 // 0x7f77a0
    lua_pushboolean(L,command==nullptr);
    return 1;
}

int ClearCommands(lua_State* L) {                                             // 0x7ff920
    auto units=ReadUnits(L,1);
    for (auto* entity:units.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (unit->mCommandQueue) unit->mCommandQueue->Clear();
        if (unit->mAttacker) unit->mAttacker->ClearTarget();
    }
    return 0;
}

template<EUnitCommandType Type> int SimpleOrder(lua_State* L) {
    auto units=ReadUnits(L,1);
    if constexpr (Type==UNITCOMMAND_KillSelf || Type==UNITCOMMAND_DestroySelf)
        if (units.mMembers.empty()) return 0;
    SUnitCommand order(Type);
    auto* command=UNIT_IssueCommand(RequireLuaSimulation(L),order,units,false,UNIT_CanIssueCommand);
    if constexpr (Type==UNITCOMMAND_Dive) return ReturnCommand(L,command);
    return 0;
}

bool SelectBuilders(const CommandUnits& source,CommandUnits& out,unsigned mask) { // 0x7fc2a0
    for (auto* entity:source.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if ((unit->GetAttributes().mCommandCaps&mask) && unit->mBuilder && unit->mBuilder->IsEnabled())
            out.Insert(unit);
    }
    return !out.mMembers.empty();
}

int FactoryRallyPoint(lua_State* L) {                                         // 0x7ffef0
    CommandUnits units;
    if (SelectBuilders(ReadUnits(L,1),units,RULEUCC_Move)) {
        auto target=ReadTarget(L,2);
        SUnitCommand order(UNITCOMMAND_Move);
        order.mTarget=target.Snapshot();
        if (auto* command=UNIT_IssueRallyCommand(RequireLuaSimulation(L),order,units,false))
            return ReturnCommand(L,command);
    }
    // Unlike IssueMove, a rejected rally order does not push a nil slot.
    return 0;
}

int ClearFactoryCommands(lua_State* L) {                                      // 0x800160
    auto units=ReadUnits(L,1);
    for (auto* entity:units.mMembers)
        if (auto* builder=static_cast<Unit*>(entity)->mBuilder) builder->ClearCommands();
    return 0;
}

int FactoryAssist(lua_State* L) {                                             // 0x800f00
    CommandUnits units;
    if (SelectBuilders(ReadUnits(L,1),units,RULEUCC_Guard)) {
        SCommandTarget target(Entity::Require(L,2));
        Issue(L,UNITCOMMAND_Guard,units,target.Snapshot());
    }
    return 0;
}

template<EUnitCommandType Group,EUnitCommandType Solo,unsigned Mask>
int FormOrder(lua_State* L) {                                                 // 0x800760, 0x8016c0, 0x8021a0, 0x802720
    CommandUnits units;
    const bool selected=Select(ReadUnits(L,1),units,Mask);
    // Arg 3 (the formation name) is ignored. All four callbacks supply ID 0.
    const float halfAngle=LuaArgument(L,4).ToNumber()*0.008726646192371845f;
    const float s=float(draw::Sine(halfAngle));
    const Quaternionf q{float(draw::Cosine(halfAngle)),s*0.f,s,s*0.f};
    CUnitCommand* issued=nullptr;
    if (selected) {
        SUnitCommand order(units.mMembers.size()>1 ? Group:Solo);
        order.mTarget=ReadTarget(L,2).Snapshot();
        order.SetFormation(0,q,1.f);
        issued=UNIT_IssueCommand(RequireLuaSimulation(L),order,units,false,UNIT_CanIssueCommand);
    }
    if constexpr (Group==UNITCOMMAND_FormMove || Group==UNITCOMMAND_FormAggressiveMove)
        return ReturnCommand(L,issued);
    return 0;
}

int CoordinateAttacks(lua_State* L) {                                         // 0x801430
    if (!lua_istable(L,1)) return 0;
    const int n=int(LuaArgument(L,1).Length());
    std::vector<CUnitCommand*> commands;
    for (int i=1;i<=n;++i) {
        lua_rawgeti(L,1,i);
        auto* command=RequireScriptObject<CUnitCommand>(L,-1);                // 0x7f7890
        InsertCoordinatedCommand(commands,commands.size(),command);
        lua_pop(L,1);
    }
    // Retain repeated elements. The original count-1 loop assumes nonempty input.
    for (std::size_t i=0;i<commands.size();++i)
        for (std::size_t j=i+1;j<commands.size();++j) {
            commands[i]->Link(*commands[j]);
            commands[j]->Link(*commands[i]);
        }
    return 0;
}

int SiloBuildNuke(lua_State* L) {                                             // 0x8019d0
    auto units=ReadUnits(L,1);
    for (auto* member:units.mMembers)
        if (auto* silo=static_cast<Unit*>(member)->mSiloBuild) silo->Build(2);
    return 0;
}

template<EUnitCommandType Type,unsigned Mask>
int Interact(lua_State* L) {                                                  // 0x8031a0, 0x803470, 0x803a60, 0x803d20
    CommandUnits units;
    if (!Select(ReadUnits(L,1),units,Mask)) return 0;
    auto* target=Entity::Require(L,2);
    units.Erase(target->AsUnit());
    if constexpr (Type==UNITCOMMAND_Repair || Type==UNITCOMMAND_Sacrifice)
        if (units.mMembers.empty()) return 0;
    Issue(L,Type,units,SCommandTarget(target).Snapshot());
    return 0;
}

int ScriptOrder(lua_State* L) {                                               // 0x8038a0
    auto units=ReadUnits(L,1);
    if (!units.mMembers.empty()) {
        SUnitCommand order(UNITCOMMAND_Script);
        order.mData=LuaObject(L,2);
        UNIT_IssueCommand(RequireLuaSimulation(L),order,units,false,UNIT_CanIssueCommand);
    }
    return 0;
}

int TransportLoad(lua_State* L) {                                             // 0x804260
    auto* carrier=Unit::Require(L,2);
    auto supplied=ReadUnits(L,1);
    CommandUnits units;
    for (auto* member:supplied.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit->mParent.Get() && !unit->mUnit77C.Get()) units.Insert(unit);
    }
    units.Insert(carrier);
    Issue(L,UNITCOMMAND_TransportLoadUnits,units,SCommandTarget(carrier).Snapshot());
    return 0;
}

template<bool Specific>
int TransportUnload(lua_State* L) {                                           // 0x804580, 0x804a00
    CommandUnits units;
    if (!Select(ReadUnits(L,1),units,RULEUCC_Transport)) return 0;
    if constexpr (Specific) {
        LuaObject object(L,2);
        const auto& category=AsEntityCategory(object);
        CommandUnits cargo;
        for (auto* transport:units.mMembers) {
            for (const auto& weak:EntityChildren(*transport)) {
                auto* child=weak.Get();
                auto* unit=child ? child->AsUnit():nullptr;
                auto* bp=unit ? unit->GetUnitBlueprint():nullptr;
                if (bp && category.mSet.Contains(bp->mBlueprintOrdinal)) cargo.Insert(unit);
            }
        }
        if (cargo.mMembers.empty()) return 0;
        for (auto* child:cargo.mMembers) units.Insert(static_cast<Unit*>(child));
    }
    auto p=ReadTarget(L,Specific?3:2).Position(false);
    auto type=Specific ? UNITCOMMAND_TransportUnloadSpecificUnits:UNITCOMMAND_TransportUnloadUnits;
    Issue(L,type,units,SCommandTarget(p).Snapshot());
    return 0;
}

RUnitBlueprint* ReadBlueprint(lua_State* L,int slot) {                         // 0x7fc730
    if (!lua_isstring(L,slot)) return nullptr;
    RResId id(LuaArgument(L,slot).ToString());
    auto* rules=RequireLuaSimulation(L).mRules;
    return rules ? rules->FindUnit(id):nullptr;
}

void ReadCells(lua_State* L,int slot,gpg::fastvector_n<SOCellPos,2>& cells) {  // 0x7fc7e0
    const int count=int(LuaArgument(L,slot).Length());
    if (count && !lua_istable(L,slot)) throw LuaRuntimeError("Expected a table");
    for (int i=1;i<=count;++i) {
        lua_rawgeti(L,slot,i);
        if (!lua_istable(L,-1)) throw LuaRuntimeError("Expected a table");
        lua_rawgeti(L,-1,2);
        lua_rawgeti(L,-2,1);
        const SOCellPos cell{std::int16_t(LuaArgument(L,-1).ToInteger()),
                             std::int16_t(LuaArgument(L,-2).ToInteger())};
        cells.InsertRange(cells.end(),&cell,&cell+1);
        lua_pop(L,3);
    }
}

int BuildMobile(lua_State* L) {                                               // 0x802ca0
    auto supplied=ReadUnits(L,1);
    auto position=ReadTarget(L,2).Position(false);
    auto* bp=ReadBlueprint(L,3);
    SUnitCommand order(UNITCOMMAND_BuildMobile);
    ReadCells(L,4,order.mCells);
    if (!bp) return 0;
    Unit* builder=nullptr;
    gpg::Vector3 best{};
    for (auto* member:supplied.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        auto p=unit->GetPosition();
        if (!unit->CanBuild(*bp) || !HasCoordinates(p)) continue;
        auto d=p-position;
        // The saved distance is accumulated Z,Y,X. Each candidate uses X,Y,Z.
        if (!builder || !HasCoordinates(best) ||
            best.z*best.z+best.y*best.y+best.x*best.x>d.x*d.x+d.y*d.y+d.z*d.z) {
            best=d;
            builder=unit;
        }
    }
    if (builder) {
        CommandUnits selected;
        selected.Insert(builder);
        order.mBlueprint=bp;
        order.mTarget=SCommandTarget(position).Snapshot();
        UNIT_IssueCommand(RequireLuaSimulation(L),order,selected,false,UNIT_CanIssueCommand);
    }
    return 0;
}

template<EUnitCommandType Type>
int ProductionOrder(lua_State* L) {                                           // 0x803740, 0x804da0
    auto supplied=ReadUnits(L,1);
    auto* bp=ReadBlueprint(L,2);
    if (!bp || supplied.mMembers.empty()) return 0;
    int count=1;
    if constexpr (Type==UNITCOMMAND_BuildFactory) {
        LuaArgument quantity(L,3);                                           // 0x7fca80
        count=quantity.IsNumber() ? quantity.ToInteger():0;
    }
    for (int i=0;i<count;++i) {
        SUnitCommand order(Type);
        order.mBlueprint=bp;
        UNIT_IssueCommand(RequireLuaSimulation(L),order,supplied,false,UNIT_CanIssueCommand);
    }
    return 0;
}

int Ability(lua_State* L) {                                                   // 0x804f40
    const char* text=LuaArgument(L,3).ToString();
    if (!text) return ReturnCommand(L,nullptr);
    const auto id=gpg::STR_ToLower(text);
    CommandUnits units;
    auto source=ReadUnits(L,1);
    for (auto* entity:source.mMembers) {                                      // 0x7fc1f0
        auto* unit=static_cast<Unit*>(entity);
        auto* ability=FindUnitAbility(*unit,id);
        if (ability && ability->mEnabled) units.Insert(unit);
    }
    if (units.mMembers.empty()) return ReturnCommand(L,nullptr);
    SUnitCommand order(UNITCOMMAND_Ability);
    order.mTarget=ReadTarget(L,2).Snapshot();
    lua_newtable(L);
    lua_pushstring(L,id.c_str());
    lua_setfield(L,-2,"AbilityId");
    order.mData=LuaObject(L,-1);
    lua_pop(L,1);
    auto* command=UNIT_IssueImmediateCommand(RequireLuaSimulation(L),order,units);
    return ReturnCommand(L,command);
}

int PodDock(lua_State* L) {                                                   // 0x8052b0
    auto units=ReadUnits(L,1);
    auto target=ReadTarget(L,2).Snapshot();
    if (!units.mMembers.empty()) Issue(L,UNITCOMMAND_Dock,units,target);
    return 0;
}

const LuaBinding orders[]{
    {"IsCommand","bool commandMatch = IsUnitState(unitCommand, commandName)",Invoke<IsCommand>},
    {"GetTargetUnit","unit = GetTargetUnit(unitCommand)",Invoke<GetTargetUnit>},
    {"GetTargetPosition","vector = GetTargetPosition(unitCommand)",Invoke<GetTargetPosition>},
    {"IsCommandDone","IsCommandDone",Invoke<IsCommandDone>},
    {"IssueClearCommands","IssueClearCommands",Invoke<ClearCommands>},
    {"IssueStop","IssueStop",Invoke<SimpleOrder<UNITCOMMAND_Stop>>},
    {"IssuePause","IssuePause",Invoke<SimpleOrder<UNITCOMMAND_Pause>>},
    {"IssueDive","IssueDive",Invoke<SimpleOrder<UNITCOMMAND_Dive>>},
    {"IssueFactoryRallyPoint","IssueFactoryRallyPoint",Invoke<FactoryRallyPoint>},
    {"IssueClearFactoryCommands","IssueClearFactoryCommands",Invoke<ClearFactoryCommands>},
    {"IssueMove","IssueMove",Invoke<Move<false>>},
    {"IssueMoveOffFactory","IssueMoveOffFactory",Invoke<Move<true>>},
    {"IssueFormMove","IssueFormMove",Invoke<FormOrder<UNITCOMMAND_FormMove,UNITCOMMAND_FormMove,RULEUCC_Move>>},
    {"IssueGuard","IssueGuard",Invoke<TargetFirst<UNITCOMMAND_Guard,RULEUCC_Guard>>},
    {"IssueEscort","IssueEscort",Invoke<TargetFirst<UNITCOMMAND_Escort,RULEUCC_Escort>>},
    {"IssueFactoryAssist","IssueFactoryAssist",Invoke<FactoryAssist>},
    {"IssueAttack","IssueAttack",Invoke<Attack>},
    {"CoordinateAttacks","CoordinateAttacks",Invoke<CoordinateAttacks>},
    {"IssueFormAttack","IssueFormAttack",Invoke<FormOrder<UNITCOMMAND_FormAttack,UNITCOMMAND_Attack,RULEUCC_Attack>>},
    {"IssueSiloBuildNuke","IssueSiloBuildNuke",Invoke<SiloBuildNuke>},
    {"IssueNuke","IssueNuke",Invoke<UnitsFirst<UNITCOMMAND_Nuke,RULEUCC_Nuke>>},
    {"IssueTeleport","IssueTeleport",Invoke<UnitsFirst<UNITCOMMAND_Teleport,RULEUCC_Teleport>>},
    {"IssuePatrol","IssuePatrol",Invoke<TargetFirst<UNITCOMMAND_Patrol,RULEUCC_Patrol>>},
    {"IssueFormPatrol","IssueFormPatrol",Invoke<FormOrder<UNITCOMMAND_FormPatrol,UNITCOMMAND_Patrol,RULEUCC_Patrol>>},
    {"IssueAggressiveMove","IssueAggressiveMove",Invoke<TargetFirst<UNITCOMMAND_AggressiveMove,RULEUCC_Move>>},
    {"IssueFormAggressiveMove","IssueFormAggressiveMove",Invoke<FormOrder<UNITCOMMAND_FormAggressiveMove,UNITCOMMAND_AggressiveMove,RULEUCC_Move>>},
    {"IssueFerry","IssueFerry",Invoke<TargetFirst<UNITCOMMAND_Ferry,RULEUCC_Ferry>>},
    {"IssueBuildMobile","IssueBuildMobile",Invoke<BuildMobile>},
    {"IssueRepair","IssueRepair",Invoke<Interact<UNITCOMMAND_Repair,RULEUCC_Repair>>},
    {"IssueSacrifice","IssueSacrifice",Invoke<Interact<UNITCOMMAND_Sacrifice,RULEUCC_Sacrifice>>},
    {"IssueUpgrade","IssueUpgrade",Invoke<ProductionOrder<UNITCOMMAND_Upgrade>>},
    {"IssueScript","IssueScript",Invoke<ScriptOrder>},
    {"IssueReclaim","IssueReclaim",Invoke<Interact<UNITCOMMAND_Reclaim,RULEUCC_Reclaim>>},
    {"IssueCapture","IssueCapture",Invoke<Interact<UNITCOMMAND_Capture,RULEUCC_Capture>>},
    {"IssueKillSelf","IssueKillSelf",Invoke<SimpleOrder<UNITCOMMAND_KillSelf>>},
    {"IssueDestroySelf","IssueDestroySelf",Invoke<SimpleOrder<UNITCOMMAND_DestroySelf>>},
    {"IssueTransportLoad","IssueTransportLoad",Invoke<TransportLoad>},
    {"IssueTransportUnload","IssueTransportUnload",Invoke<TransportUnload<false>>},
    {"IssueTeleportToBeacon","IssueTeleportToBeacon",Invoke<UnitsFirst<UNITCOMMAND_TransportUnloadUnits,RULEUCC_Transport>>},
    {"IssueTransportUnloadSpecific","IssueTransportUnloadSpecific",Invoke<TransportUnload<true>>},
    {"IssueBuildFactory","IssueBuildFactory",Invoke<ProductionOrder<UNITCOMMAND_BuildFactory>>},
    {"IssueAbility","IssueAbility( units, target, abilityId )",Invoke<Ability>},
    {"IssuePodDock","IssuePodDock",Invoke<PodDock>}
};
} // namespace

SimOrderLuaBindings::SimOrderLuaBindings(LuaInitGroups& groups,Sim* simulation) {
    Unit::RegisterReflection();
    CUnitCommand::RegisterReflection();
    UNITCOMMAND_RegisterEnums();
    for (auto& order:orders)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,order,"<global>",nullptr,simulation));
}
} // namespace Moho
