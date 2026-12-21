#include "CommandFire.h"
#include "CommandDestination.h"
#include "AiAttacker.h"
#include "AiNavigator.h"
#include "CommandTaskActions.h"
#include "DrawMath.h"
#include "EntityScript.h"
#include "LuaVectorMath.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"

namespace Moho {
void CommandTaskActions::SetWeaponTarget(UnitWeapon& weapon,const SCommandTarget& target) noexcept {
    weapon.SetTarget(target);
}
void CommandTaskActions::FireWeapon(UnitWeapon& weapon) {
    weapon.Fire();
}

void CommandTaskActions::AdjustDestination(Unit& unit,gpg::Vector3& point,gpg::Rect2f& excluded,
                                           bool fullMap,bool unitStep) {
    AdjustCommandDestination(unit,point,excluded,fullMap,unitStep ? 1 : 0);
}

namespace {
CommandTaskActions& ActionsFor(Sim* sim) noexcept {
    static CommandTaskActions defaults;
    return sim && sim->mCommandActions ? *sim->mCommandActions : defaults;
}
} // namespace

CommandTaskActions& RequireCommandActions(Sim* sim) {
    if (!sim) throw std::logic_error("simulation command actions unavailable");
    return ActionsFor(sim);
}

CUnitFireAtTask::CUnitFireAtTask(CCommandTask& parent,const SCommandTarget& target)
    : CCommandTask(parent),mParent(&parent),mSilo(ESiloType(2)) {
    mTarget=target;
    if (auto* attacker=mUnit->mAttacker) {
        for (unsigned i=0;i<attacker->WeaponCount();++i) {
            auto* weapon=attacker->WeaponAt(i);
            if (!weapon || !weapon->mBlueprint) continue;
            auto& bp=*weapon->mBlueprint;
            if (!bp.mManualFire) continue;
            if ((mSilo==2 && bp.mNukeWeapon) ||
                (mSilo==0 && !bp.mNukeWeapon && bp.mAntiNukeWeapon)) {
                mWeapon=weapon;
                break;
            }
        }
    }
}

CUnitFireAtTask::~CUnitFireAtTask() {
    if (mWeapon) ActionsFor(mSim).SetWeaponTarget(*mWeapon,SCommandTarget{});
    if (mUnit) mUnit->mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_Busy);
}

int CUnitFireAtTask::Execute() {
    if (!mWeapon || !mWeapon->mEnabled) {
        if (mResultOut) *mResultOut=AIRESULT_Ignored;
        return kTaskDone;
    }
    auto* nav=mUnit->mNavigator;
    float minimum=mWeapon->mAttributes.mMinRadius,maximum=mWeapon->mAttributes.mMaxRadius;
    auto delta=mUnit->GetPosition()-mTarget.Position(false);
    float distance=float(draw::Sqrt(delta.z*delta.z+delta.x*delta.x));
    switch (mUnknown24) {
    case 0:
        if (minimum>distance || distance>maximum) {
            if (!mUnit->HasUnitMotion() || !nav) return kTaskDone;
            if (nav->GetStatus()==AINAVSTATUS_Idle) {
                gpg::Vector3 point;
                if (minimum>distance) {
                    auto away=mUnit->GetPosition()-mTarget.Position(false);
                    draw::SetMagnitude(away,minimum*1.1f);
                    point=mTarget.Position(false)+away;
                } else {
                    point=mTarget.Position(false);
                }
                gpg::Rect2f bounds{};
                auto* army=mUnit->mArmy;
                RequireCommandActions(mSim).AdjustDestination(*mUnit,point,bounds,
                                                              army && army->Flag194(),false);
                auto* fp=mUnit->GetFootprint();
                if (!fp) throw std::logic_error("fire command requires a footprint");
                nav->SetGoal(NavigationGoal(FootprintCell(*fp,point)),false);
            }
            return 1;
        }
        if (mUnit->HasUnitMotion() && nav) nav->AbortMove(true);
        if (!mWeapon->HasAmmo() && mUnit->mSiloBuild) {
            ++mUnknown24;
            return 1;
        }
        mUnknown24=2;
        return 0;
    case 1:
        if (mWeapon->HasAmmo()) ++mUnknown24;
        return 10;
    case 2:
        if (!mUnit->HasState(UNITSTATE_Busy)) {
            auto& actions=ActionsFor(mSim);
            // Any of the three Lua events can release a script object.
            auto* destroyed=mDestroyed;
            ScopedWeakPtr<CScriptObject> alive(mWeapon);
            if (mSilo==2) CallEntityMethod(*mUnit,"OnNukeLaunched");
            if (destroyed && *destroyed) return kTaskAgain;
            if (alive.Get()) actions.SetWeaponTarget(*mWeapon,mTarget);
            if (destroyed && *destroyed) return kTaskAgain;
            if (alive.Get()) actions.FireWeapon(*mWeapon);
            if (destroyed && *destroyed) return kTaskAgain;
            if (!alive.Get()) mWeapon=nullptr;
            ++mUnknown24;
        }
        return 3;
    case 3:
        if (mUnit->HasState(UNITSTATE_Busy)) ++mUnknown24;
        return 3;
    case 4:
        return mUnit->HasState(UNITSTATE_Busy) ? 3 : kTaskDone;
    default:
        return kTaskDone;
    }
}

CUnitFireAtTask* CreateFireAtTask(CCommandTask& parent,const SCommandTarget& target) {
    return new CUnitFireAtTask(parent,target);
}
} // namespace Moho
