#include "UserCommandMode.h"
#include "ArmyVariableData.h"
#include "BoundsReflect.h"
#include "STIMap.h"
#include "CommandPath.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
// CVTTSS2SI in the playable-area test truncates toward zero.
int Cell(float x) {
    return x>=-2147483648.f && x<2147483648.f ? int(x) : std::numeric_limits<int>::min();
}

bool Contains(const gpg::Rect2i& area,gpg::Vector3 p) {                         // 0xaa0cc0
    int x=Cell(p.x),z=Cell(p.z);
    return x>=area.x0 && x<area.x1 && z>=area.y0 && z<area.y1;
}

BVIntSet EntityIds(const UserOrderContext::Units& units) {                     // 0xaa0cf0
    BVIntSet ids;
    for (auto* unit:units) ids.Add(unit->mId.value);
    return ids;
}
UserOrderContext::Units Gather(const UserSelection& selection) {
    UserOrderContext::Units units;
    units.reserve(selection.size());
    for (auto& item:selection)
        if (auto* unit=dynamic_cast<UserUnit*>(item.second.Get())) units.push_back(unit);
    return units;
}
} // namespace

bool UserOrderContext::InBounds(const SSTITarget& target,bool factory) const {
    if (target.mType==STITARGET_None) return true;
    gpg::Vector3 p=target.mPosition;
    if (target.mType==STITARGET_Entity) {
        auto it=entities.find(target.mEntity.value);
        // The factory route starts with (-1,-1) in XZ before looking up
        // the entity, while a regular order uses the invalid vector.
        if (it!=entities.end() && it->second) p=it->second->mPosition;
        else p=factory?gpg::Vector3{-1,0,-1}:InvalidVector3f();
    }
    return InBounds(p);
}

bool UserOrderContext::InBounds(gpg::Vector3 p) const {
    if (!HasCoordinates(p) || view.army>=armies.size() || !armies[view.army]) return true;
    auto& army=*armies[view.army];
    if (!army.mUnknown10C && playable && !Contains(*playable,p)) return false;
    if (army.mUnknown16C>0) {
        float x=army.mPoint164.x+army.mPoint174.x-p.x;
        float z=army.mPoint164.y+army.mPoint174.y-p.z;
        if (std::sqrt(z*z+x*x)>army.mUnknown170) return false;
    }
    return true;
}

void UserOrderContext::Issue(const Units& units,SUnitCommand order,bool clear,bool immediate) {
    Submit(units,order,clear,immediate,false);
}

void UserOrderContext::IssueFactory(const Units& units,SUnitCommand order,bool clear) {
    Submit(units,order,clear,false,true);
}

void UserOrderContext::IssueFactory(const UserSelection& selection,const SUnitCommand& order,bool clear) {
    IssueFactory(Gather(selection),order,clear);
}

void UserOrderContext::Submit(const Units& units,SUnitCommand& order,bool clear,bool immediate,bool factory) {
    // The ID is consumed even when the no-rush or playable-area check fails.
    order.mId=int(commands.AllocateId());
    if ((unsigned(order.mId)>>24)==255 || !InBounds(order.mTarget,factory)) return;
    bool mobile=!factory && units.size()==1 && units.front()->mAlternateQueue &&
                order.mType==UNITCOMMAND_BuildFactory;
    if (order.mType>=UNITCOMMAND_BuildSiloNuke && order.mType<=UNITCOMMAND_BuildSiloRedirectNuke)
        immediate=true;
    auto ids=EntityIds(units);
    auto beat=factory?driver.IssueFactoryCommand(ids,order,clear):
              mobile?driver.IssueMobileFactoryCommand(ids,order,clear):
                     driver.IssueCommand(ids,order,clear,immediate);
    auto& command=commands.Create(SSTICommandConstantData(order),true,beat);
    command.Apply(SSTICommandVariableData(order));
    for (auto* unit:units) {
        auto& queue=factory?unit->mFactoryQueue:mobile?unit->mAlternateQueue:unit->mQueue;
        // The 500-entry limit only suppresses local prediction. The order
        // was already sent and the simulation may replace the queue later.
        if (!queue || (queue->Commands().size()>500 && !clear)) continue;
        if (clear) queue->Clear(beat);
        queue->Add(command,beat,unsigned(order.mUnknown08));
    }
    NotifyIssued(units,order,clear);
    if (auto flag=refresh.lock()) *flag=true;
}

void UserOrderContext::NotifyIssued(const Units& units,const SUnitCommand& order,bool clear) {
    if (onIssued) onIssued(units,order,clear);
    else OnUserCommandIssued(*this,units,order,clear);
}

void UserOrderContext::NotifyIssued(const UserSelection& selection,const SUnitCommand& order,
                                    bool clear) {
    NotifyIssued(Gather(selection),order,clear);
}

void UserOrderContext::Issue(UserSelection& selection,const SUnitCommand& order,bool clear,bool immediate) {
    Units units;
    units.reserve(selection.size());
    for (auto it=selection.begin();it!=selection.end();) {
        auto* entity=it->second.Get();
        if (!entity) {
            it=selection.erase(it);
            continue;
        }
        if (auto* unit=dynamic_cast<UserUnit*>(entity)) units.push_back(unit);
        ++it;
    }
    Issue(units,order,clear,immediate);
}

void UserOrderContext::IncreaseCount(UserCommand& cmd,int count) {
    cmd.Increase(driver.IncreaseCommandCount(cmd.mConstant.mId,count),count);
}
void UserOrderContext::DecreaseCount(UserCommand& cmd,int count) {
    cmd.Decrease(driver.DecreaseCommandCount(cmd.mConstant.mId,count),count);
}
void UserOrderContext::SetTarget(UserCommand& cmd,const UserCommandTarget& target) {
    if (target.type!=STITARGET_None) {
        auto point=target.Position();
        if (!InBounds(point)) return;
        switch (cmd.Type()) {
        case UNITCOMMAND_TransportLoadUnits: {
            auto* unit=dynamic_cast<UserUnit*>(target.Entity());
            if (!unit || !(unit->HasCategory(rules,"FERRYBEACON") ||
                           unit->HasCategory(rules,"TRANSPORTATION") ||
                           unit->HasCategory(rules,"AIRSTAGINGPLATFORM"))) return;
            break;
        }
        case UNITCOMMAND_BuildMobile: {
            auto* bp=dynamic_cast<RUnitBlueprint*>(cmd.mConstant.mBlueprint);
            if (!bp || std::find(bp->mCategories.begin(),bp->mCategories.end(),"COMMAND")
                       !=bp->mCategories.end()) return;
            break;
        }
        case UNITCOMMAND_Move:
        case UNITCOMMAND_Attack:
        case UNITCOMMAND_Patrol:
        case UNITCOMMAND_FormMove:
        case UNITCOMMAND_FormAttack:
        case UNITCOMMAND_FormPatrol:
        case UNITCOMMAND_Guard: {
            if (!HasCoordinates(point)) break;
            int x=Cell(point.x),z=Cell(point.z);
            bool reachable=false;
            for (auto& member:cmd.Members(entities)) {
                auto* unit=dynamic_cast<UserUnit*>(member.second.Get());
                if (!unit) continue;
                auto mode=unsigned(unit->mUnitVariable.mMovement);
                if (mode<1 || mode>9) { reachable=true;break; }
                auto type=unit->mUnitVariable.mPathMove;
                if (!PathAllowed(paths,x,z,type,100)) continue;
                SOCellPos from{std::int16_t(Cell(unit->mPosition.x)),std::int16_t(Cell(unit->mPosition.z))};
                if (PathConnected(paths,type,from,{std::int16_t(x),std::int16_t(z)})) {
                    reachable=true;
                    break;
                }
            }
            if (!reachable) return;
            break;
        }
        default: break;
        }
    }
    auto beat=driver.SetCommandTarget(cmd.mConstant.mId,target.ToSimulation());
    cmd.SetTarget(beat,target);
}

void UserOrderContext::SetType(UserCommand& cmd,EUnitCommandType type) {
    cmd.SetType(driver.SetCommandType(cmd.mConstant.mId,type),type);
}
void UserOrderContext::SetCells(UserCommand& cmd,const gpg::fastvector<SOCellPos>& cells,gpg::Vector3 p) {
    cmd.SetCells(driver.SetCommandCells(cmd.mConstant.mId,cells,p),cells,p);
}
void UserOrderContext::Remove(UserCommand* cmd,UserUnit* unit) {
    if (!cmd || !unit) return;
    auto beat=driver.RemoveUnitFromCommand(cmd->mConstant.mId,unit->mId);
    if (unit->mQueue) unit->mQueue->Remove(*cmd,beat);
}
void UserOrderContext::RemoveLast(const Units& units) {
    for (auto* unit:units) if (unit && unit->mQueue) Remove(unit->mQueue->Last(),unit);
    if (auto flag=refresh.lock()) *flag=true;
}
void UserOrderContext::RemoveLast(const UserSelection& selection) {
    RemoveLast(Gather(selection));
}
} // namespace Moho
