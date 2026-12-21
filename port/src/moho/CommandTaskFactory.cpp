#include "CommandTaskFactory.h"
#include "AiTransport.h"
#include "CommandControl.h"
#include "CommandCosts.h"
#include "CommandCostume.h"
#include "CommandFire.h"
#include "CommandGroups.h"
#include "CommandInteract.h"
#include "CommandMove.h"
#include "CommandNavigation.h"
#include "EntityRuntime.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "ReconBlip.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "gpg/Log.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
CCommandTask& Parent(CCommandTask* parent) {
    if (!parent) throw std::logic_error("queued command needs a parent task");
    return *parent;
}

Entity* TargetEntity(const CUnitCommand& cmd) {                               // 0x692910
    return cmd.mTarget.mEntity.Get();
}
Unit* TargetUnit(const CUnitCommand& cmd) {                                   // 0x6bee80
    auto* target=TargetEntity(cmd);
    return target?target->AsUnit():nullptr;
}
Unit* TargetOrBlipSource(const CUnitCommand& cmd) {
    if (auto* target=TargetEntity(cmd)) {
        if (auto* unit=target->AsUnit()) return unit;
        if (auto* blip=target->AsBlip()) return blip->mSource.Get();
    }
    return nullptr;
}

NavigationGoal Goal(Unit& unit,CUnitCommand& cmd) {
    return NavigationGoal(CommandGoalCell(cmd,unit));
}
NavigationGoal AtPosition(Unit& unit,const gpg::Vector3& position) {
    auto* fp=unit.GetFootprint();
    if (!fp) throw std::logic_error("command needs a unit footprint");
    return NavigationGoal(FootprintCell(*fp,position));
}

bool Matches(const std::string& a,const std::string& b) {
    return gpg::STR_ToLower(a.c_str())==gpg::STR_ToLower(b.c_str());
}
bool CanStartUpgrade(Unit& unit,const RUnitBlueprint& next) {
    auto* current=unit.GetUnitBlueprint();
    if (!current) return false;
    auto& seed=next.mGeneral.mSeedUnit.mName;
    if (!seed.empty()) return Matches(current->mBlueprintId,seed);
    return Matches(current->mGeneral.mUpgradesTo.mName,next.mBlueprintId) ||
           Matches(current->mBlueprintId,next.mGeneral.mUpgradesFrom.mName);
}
} // namespace

CCommandTask* DetachFromTransportCommand(CCommandTask& parent) {
    auto& unit=*parent.mUnit;
    if (auto* entity=unit.mParent.Get())
        if (auto* carrier=entity->AsUnit())
            if (carrier->mTransport) carrier->mTransport->Detach(&unit);
    return nullptr;
}

void CommandTaskFactory::BecameIdle(Unit& unit) { NotifyCommandIdle(unit); }
void CommandTaskFactory::CommandAdded(Unit& unit) { UpdateCommandSpeed(unit); }

CCommandTask* CommandTaskFactory::CreateTask(CCommandTask* parent,Unit& unit,CUnitCommand& cmd) {
    auto* result=Dispatch(parent,unit,cmd);
    if (!result) return nullptr;
    auto* first=unit.mCommandQueue?unit.mCommandQueue->Front():nullptr;
    if (first && first->mUnknown121 && unit.mNavigationAgent && unit.mNavigationAgent->HasGroup()) {
        // 0x6d5cc4 pushes the sync child above the primary task but returns
        // the primary pointer. Protect an unattached root on factory failure.
        std::unique_ptr<CCommandTask> detached(result->mThread?nullptr:result);
        GroupSync(parent,unit,*unit.mSim,cmd.mTarget.Position(false));
        detached.release();
    }
    return result;
}

CCommandTask* CommandTaskFactory::Dispatch(CCommandTask* parent,Unit& unit,CUnitCommand& cmd) {
    auto type=cmd.mVariable.mType;
    auto ref=gpg::REF_MakeDynamic(cmd.mConstant.mBlueprint);
    auto cast=gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<RUnitBlueprint>());
    auto* next=static_cast<RUnitBlueprint*>(cast.mObj);
    if (!HasCommandCapability(unit.GetAttributes().mCommandCaps,type)) return nullptr;
    auto& target=cmd.mTarget;
    switch (type) {
    case UNITCOMMAND_Stop:
        LeaveCommandGroup(unit);
        return StopCommand(Parent(parent));
    case UNITCOMMAND_Pause:
        SetCommandPaused(unit,!unit.mUnitVariable.mFlags68[3]);
        return nullptr;
    case UNITCOMMAND_Move:
        if (!CanNavigateToCommand(unit,cmd)) return nullptr;
        LeaveCommandGroup(unit);
        return CreateMoveTask(Parent(parent),target.Position(false),false);
    case UNITCOMMAND_Jump:
        if (unit.HasState(UNITSTATE_Jumping)) return nullptr;
        FormCommandGroups(unit,cmd);
        return Jump(Parent(parent),cmd,target.Position(false));
    case UNITCOMMAND_AssistMove: {
        LeaveCommandGroup(unit);
        CommandUnits snapshot=cmd.mUnits,transports,ground;
        for (auto* entity:snapshot.mMembers) {
            auto* member=entity?entity->AsUnit():nullptr;
            if (!member) continue;
            if (member->HasCategory("TRANSPORTATION")) transports.Insert(member);
            else if (member->HasCategory("MOBILE") && member->HasCategory("LAND"))
                ground.Insert(member);
        }
        if (transports.mMembers.empty() || ground.mMembers.empty()) return nullptr;
        if (unit.HasCategory("TRANSPORTATION")) return AssistMove(Parent(parent),Goal(unit,cmd));
        return CreateMoveTask(Parent(parent),target.Position(false),true);
    }
    case UNITCOMMAND_FormMove:
        FormCommandGroups(unit,cmd);
        if (unit.mNavigationAgent && unit.mNavigationAgent->HasGroup())
            return CreateFormMoveTask(Parent(parent),target.Position(false));
        return CreateMoveTask(Parent(parent),target.Position(false),false);
    case UNITCOMMAND_BuildFactory:
        if (!next || !unit.CanBuild(*next)) return nullptr;
        LeaveCommandGroup(unit);
        return FactoryBuild(Parent(parent),*next,&cmd,nullptr);
    case UNITCOMMAND_BuildMobile:
        // 0x6d4486 inlines the same category test as 0x79d170, then
        // invokes that method before constructing the mobile task.
        if (!next || !unit.CanBuild(*next) || !unit.CanBuild(*next)) return nullptr;
        LeaveCommandGroup(unit);
        return MobileBuild(Parent(parent),*next,target.Position(false),cmd.mConstant.mOrientation,
                           cmd.mVariable.mSecondaryTarget.mPosition);
    case UNITCOMMAND_BuildAssist:
        gpg::LOG_Printf("UNITCOMMAND_BuildAssist not implemented");
        return nullptr;
    case UNITCOMMAND_Attack:
        LeaveCommandGroup(unit);
        return Attack(Parent(parent),target,nullptr);
    case UNITCOMMAND_FormAttack:
        FormCommandGroups(unit,cmd);
        return FormAttack(Parent(parent),target);
    case UNITCOMMAND_BuildSiloAntiNuke:
    case UNITCOMMAND_BuildSiloRedirectNuke:
        if (unit.mSiloBuild) unit.mSiloBuild->Build(1);
        return nullptr;
    case UNITCOMMAND_BuildSiloNuke:
    case UNITCOMMAND_BuildSiloEMP:
        if (unit.mSiloBuild) unit.mSiloBuild->Build(2);
        return nullptr;
    case UNITCOMMAND_Nuke:
    case UNITCOMMAND_EMP:
        if (!unit.mSiloBuild || unit.mSiloBuild->Ammo(2)<=0) return nullptr;
        return CreateFireAtTask(Parent(parent),target);
    case UNITCOMMAND_Teleport:
        FormCommandGroups(unit,cmd);
        return Teleport(Parent(parent),target,unit,unit.GetTransform(),true);
    case UNITCOMMAND_Dive: {
        auto goal=AtPosition(unit,unit.GetPosition());
        goal.layer=ELayer(unit.mVariable.mLayer==4?8:4);
        if (!unit.mUnitMotion) throw std::logic_error("dive command needs unit motion");
        return ChangeLayerCommand(Parent(parent),goal);
    }
    case UNITCOMMAND_Guard:
        if (!target.IsValid()) return StopCommand(Parent(parent));
        FormCommandGroups(unit,cmd);
        return Guard(Parent(parent),target);
    case UNITCOMMAND_Escort:
        if (!target.IsValid()) return StopCommand(Parent(parent));
        LeaveCommandGroup(unit);
        return Escort(Parent(parent),target);
    case UNITCOMMAND_Patrol:
    case UNITCOMMAND_AggressiveMove:
        if (!CanNavigateToCommand(unit,cmd)) return nullptr;
        LeaveCommandGroup(unit);
        return Patrol(Parent(parent),Goal(unit,cmd),type==UNITCOMMAND_AggressiveMove);
    case UNITCOMMAND_Ferry:
        LeaveCommandGroup(unit);
        return Ferry(Parent(parent),unit.GetPosition());
    case UNITCOMMAND_FormPatrol:
    case UNITCOMMAND_FormAggressiveMove:
        FormCommandGroups(unit,cmd);
        return FormPatrol(Parent(parent),Goal(unit,cmd));
    case UNITCOMMAND_Reclaim:
        LeaveCommandGroup(unit);
        return Reclaim(Parent(parent),target);
    case UNITCOMMAND_Capture:
        LeaveCommandGroup(unit);
        return Capture(Parent(parent),target);
    case UNITCOMMAND_Upgrade:
        if (!next || !CanStartUpgrade(unit,*next)) return nullptr;
        return Upgrade(Parent(parent),*next);
    case UNITCOMMAND_Script:
        return Script(Parent(parent),cmd.mData);
    case UNITCOMMAND_Repair: {
        LeaveCommandGroup(unit);
        auto* other=TargetOrBlipSource(cmd);
        if (!other || other->HasState(UNITSTATE_BeingRepaired)) return nullptr;
        return Repair(Parent(parent),*other);
    }
    case UNITCOMMAND_Sacrifice: {
        LeaveCommandGroup(unit);
        auto* other=TargetOrBlipSource(cmd);
        if (!other) return nullptr;
        return Sacrifice(Parent(parent),SCommandTarget(other));
    }
    case UNITCOMMAND_AssistCommander:
        LeaveCommandGroup(unit);
        return PodAssist(Parent(parent));
    case UNITCOMMAND_Dock: {
        LeaveCommandGroup(unit);
        auto* resolved=target.Resolve();
        auto* other=resolved?resolved->AsUnit():nullptr;
        if (!other || !unit.HasCategory("POD") || !other->HasCategory("PODSTAGINGPLATFORM")) return nullptr;
        return PodDock(Parent(parent));
    }
    case UNITCOMMAND_TransportLoadUnits:
    case UNITCOMMAND_TransportReverseLoadUnits:
    case UNITCOMMAND_TransportUnloadUnits:
    case UNITCOMMAND_TransportUnloadSpecificUnits:
        LeaveCommandGroup(unit);
        return Transport(Parent(parent),unit,cmd);
    case UNITCOMMAND_DetachFromTransport:
        LeaveCommandGroup(unit);
        return DetachFromTransportCommand(Parent(parent));
    case UNITCOMMAND_KillSelf:
        LeaveCommandGroup(unit);
        return KillSelfCommand(Parent(parent));
    case UNITCOMMAND_DestroySelf:
        LeaveCommandGroup(unit);
        MarkDestroyed(*Parent(parent).mUnit);
        return nullptr;
    case UNITCOMMAND_Resurrect: {
        auto* other=TargetOrBlipSource(cmd);
        if (!other || !other->HasState(UNITSTATE_Resurrectable)) return nullptr; // 0x794730
        return CreateResurrectTask(Parent(parent),other);
    }
    case UNITCOMMAND_OpenVendor:
        if (auto* other=TargetOrBlipSource(cmd)) return CreateOpenVendorTask(Parent(parent),other);
        return nullptr;
    case UNITCOMMAND_SetCostume:
        return CreateCommandCostume(unit,cmd.mData);
    case UNITCOMMAND_Ability:
        if (CanStartAbility(unit,cmd.mData)) return Ability(parent,unit,*unit.mSim,cmd);
        return nullptr;
    default:
        return nullptr;
    }
}

CCommandTask* CommandTaskFactory::LoadInto(CCommandTask& parent,Unit& carrier,bool reverse) {
    if (carrier.HasCategory("CARRIER")) return CarrierLand(parent,carrier);
    if (carrier.HasCategory("AIRSTAGINGPLATFORM"))
        return reverse?CallAirStaging(parent,carrier):Refuel(parent,carrier);
    if (carrier.HasCategory("TELEPORTATION")) return CallTeleport(parent,carrier);
    return carrier.mUnknown9AF?CallTransport(parent,carrier):CallLandTransport(parent,carrier);
}

CCommandTask* CommandTaskFactory::Transport(CCommandTask& parent,Unit& unit,CUnitCommand& cmd) {
    auto& target=cmd.mTarget;
    if (cmd.mVariable.mType==UNITCOMMAND_TransportLoadUnits) {
        auto* resolved=target.Resolve();
        auto* other=resolved?resolved->AsUnit():nullptr;
        if (!other) return nullptr;
        if ((other->HasCategory("FERRYBEACON") && !other->HasCategory("TELEPORTATIONTERMINUS")) ||
            (other->HasCategory("FACTORY") && !other->HasCategory("AIRSTAGINGPLATFORM") &&
             !other->HasCategory("TELEPORTATION"))) {
            FormCommandGroups(unit,cmd);
            return WaitForFerry(parent,Goal(unit,cmd),TargetUnit(cmd));
        }
        if (other!=&unit) return LoadInto(parent,*other,false);
        CommandUnits passengers=cmd.mUnits;
        passengers.Erase(&unit);                                               // 0x6a7430, 0x6a7310
        if (unit.HasCategory("CARRIER")) return CarrierRetrieve(parent,passengers);
        auto& members=passengers.mMembers;
        for (auto** it=members.begin();it!=members.end();) {
            auto* passenger=*it?(*it)->AsUnit():nullptr;
            if (passenger && passenger->mUnit77C.Get()) members.EraseRange(it,it+1);
            else ++it;
        }
        if (unit.HasCategory("AIRSTAGINGPLATFORM")) return nullptr;
        return LoadUnits(parent,passengers);
    }
    if (cmd.mVariable.mType==UNITCOMMAND_TransportReverseLoadUnits) {
        auto* other=TargetUnit(cmd);
        if (other==&unit) {
            for (auto* member:cmd.mUnits.mMembers) {
                auto* carrier=member?member->AsUnit():nullptr;
                if (carrier && carrier!=&unit) {
                    // 0x6d51de attaches the task, then explicitly clears EAX.
                    LoadInto(parent,*carrier,true);
                    break;
                }
            }
            return nullptr;
        }
        if (!unit.mTransport || !other) return nullptr;
        CommandUnits passengers;
        passengers.Insert(other);
        if (unit.HasCategory("CARRIER")) return CarrierRetrieve(parent,passengers);
        return LoadUnits(parent,passengers);
    }
    auto* carrier=unit.mTransport;
    if (!carrier) return nullptr;
    if (carrier->IsTeleporter() && !carrier->IsTerminus())
        return TeleportCommand(parent,target);
    if (carrier->GetCargo(false).mMembers.empty()) return nullptr;
    if (unit.HasCategory("CARRIER"))
        return CarrierLaunch(parent,AtPosition(unit,target.Position(false)),cmd.mUnits);
    if (carrier->UseCommandGoal()) {
        FormCommandGroups(unit,cmd);
        return UnloadUnits(parent,Goal(unit,cmd),cmd.mUnits,nullptr);
    }
    return UnloadUnits(parent,AtPosition(unit,target.Position(false)),cmd.mUnits,nullptr);
}
} // namespace Moho
