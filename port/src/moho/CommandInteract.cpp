#include "CommandInteract.h"
#include "AiNavigator.h"
#include "BuildOccupancy.h"
#include "CommandTaskActions.h"
#include "DrawBounds.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "VendorBlueprint.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Moho {
bool UnitVendor::Use(CommandUnits& users) {
    bool used=mUnit->GetUnitBlueprint()->mVendor.mAutoVend
        ? AutoVend(users) : RequireCommandActions(mUnit->mSim).ShowVendor(*this,users);
    if (used && mUnit->GetUnitBlueprint()->mVendor.mKillWhenUsed)
        RequireCommandActions(mUnit->mSim).Kill(*mUnit,nullptr,"VendorUsed",0);
    return used;
}

bool UnitVendor::AutoVend(CommandUnits& users) {
    if (users.mMembers.empty()) return false;
    auto& actions=RequireCommandActions(mUnit->mSim);
    bool costume=actions.VendCostumes(*this,users,mBlueprint->mCostumeItems);
    bool weapon=actions.VendWeapons(*this,users,mBlueprint->mWeaponItems);
    return costume || weapon;
}

CCommandTask* KillSelfCommand(CCommandTask& task) {
    RequireCommandActions(task.mSim).Kill(*task.mUnit,task.mUnit,"Damage",0);
    return nullptr;
}

namespace {
bool InMap(Unit& source,const Unit& target) {
    return source.mArmy->Flag194() ||
           WithinMap(*source.mSim->mMap,target.GetPosition(),0,false);
}

bool CanStandHere(CCommandTask& task) {
    auto& unit=*task.mUnit;
    auto& p=unit.GetPosition();
    return task.mSim->mOccupancy->CenterLayers({p.x,p.z},*unit.GetFootprint())!=0;
}

struct Separation {
    double distance;
    float width,skirt;
    Separation(const Unit& source,const Unit& target,const RUnitBlueprint& bp) {
        auto d=source.GetPosition()-target.GetPosition();
        distance=draw::Sqrt(d.x*d.x+d.z*d.z);
        auto& f=*source.GetFootprint();
        width=std::max(f.mSizeX,f.mSizeZ);
        skirt=std::max(bp.mPhysics.mSkirtSizeX,bp.mPhysics.mSkirtSizeZ);
    }
};

int FaceTarget(CCommandTask& task,const Unit& target,bool vend) {
    auto& source=*task.mUnit;
    auto axes=draw::RotationAxes(source.GetTransform().rotation);
    auto forward=draw::Unit({axes.row[2].x,0,axes.row[2].z});
    auto dir=target.GetPosition()-source.GetPosition();
    dir.y=0;
    draw::Normalize(dir);
    float x=forward.x*dir.x,y=forward.y*dir.y,z=forward.z*dir.z;
    if ((vend ? x+z+y : z+y+x)>.95f) {
        source.mUnitMotion->SetHeading({});
        task.mUnknown24=3;
        return 0;
    }
    source.mUnitMotion->SetHeading(dir);
    return 1;
}
} // namespace

CUnitResurrectTask::CUnitResurrectTask(CCommandTask& parent,Unit* target)
    : CCommandTask(parent),mTarget(target) {}

CUnitResurrectTask::~CUnitResurrectTask() {
    if (mUnknown24==1 && mUnit) ReleaseCommandArea(*mUnit);
    if (mResultOut) *mResultOut=mUnknown24==4 ? AIRESULT_Success : AIRESULT_Fail;
}

int CUnitResurrectTask::Execute() {
    auto* target=mTarget.Get();
    if (!target || target==mUnit || !target->HasState(UNITSTATE_Resurrectable)) return kTaskDone;
    switch (mUnknown24) {
    case 0: {
        if (!InMap(*mUnit,*target)) return 1;
        bool stand=CanStandHere(*this);
        Separation s(*mUnit,*target,*target->GetUnitBlueprint());
        // The first range check subtracts the difference, the second
        // subtracts each width individually. Only the latter uses a sum.
        if (!stand || float(s.distance)-(s.width-s.skirt)>1) {
            (void)UnitSkirtBounds(*target); // discarded by the original before adjustment
            auto point=target->GetPosition();
            gpg::Rect2f bounds{};
            auto& actions=RequireCommandActions(mSim);
            actions.AdjustDestination(*mUnit,point,bounds,mUnit->mArmy->Flag194(),true);
            auto& fp=*mUnit->GetFootprint();
            ReserveCommandArea(*mUnit,fp.Bounds(SCoordsVec2{point.x,point.z}),false);
            actions.MoveTo(*this,NavigationGoal(FootprintCell(*mUnit->GetFootprint(),point)),nullptr,false);
        }
        ++mUnknown24;
        return 0;
    }
    case 1: {
        mUnknown24=2;
        ReleaseCommandArea(*mUnit);
        Separation s(*mUnit,*target,*target->GetUnitBlueprint());
        if (float(s.distance)-s.width-s.skirt>2) return kTaskDone;
        if (mUnit->mNavigator) mUnit->mNavigator->AbortMove(true);
        [[fallthrough]];
    }
    case 2:
        return FaceTarget(*this,*target,false);
    case 3:
        RequireCommandActions(mSim).Resurrect(*target,mUnit,"Ressurect",1);
        ++mUnknown24;
        return kTaskDone;
    default:
        return kTaskDone;
    }
}

CUnitOpenVendorTask::CUnitOpenVendorTask(CCommandTask& parent,Unit* target)
    : CCommandTask(parent),mTarget(target) {}

CUnitOpenVendorTask::~CUnitOpenVendorTask() {
    if (mUnknown24==0 && mUnit) ReleaseCommandArea(*mUnit);
    if (mResultOut) *mResultOut=mUnknown24==4 ? AIRESULT_Success : AIRESULT_Fail;
}

int CUnitOpenVendorTask::Execute() {
    auto* target=mTarget.Get();
    if (!target || target->IsDead()) return kTaskDone;
    switch (mUnknown24) {
    case 0: {
        if (!InMap(*mUnit,*target)) return 1;
        auto& bp=*target->GetUnitBlueprint();
        float range=float(bp.mVendor.mOpenRange);
        bool stand=CanStandHere(*this);
        Separation s(*mUnit,*target,bp);
        // Here the x87 stack retains the unrounded square root and absolute difference.
        if (!stand || s.distance-(std::abs(double(s.width)-s.skirt)+range)>1) {
            auto p=FootprintCell(*target->GetFootprint(),target->GetPosition());
            gpg::Rect2i area{int(p.x-range),int(p.z-range),
                             int(bp.mPhysics.mSkirtSizeX+p.x+range),
                             int(bp.mPhysics.mSkirtSizeZ+p.z+range)};
            auto r=UnitSkirtBounds(*target);
            gpg::Rect2i inner{int(r.x0),int(r.y0),int(draw::Ceil(r.x1)),int(draw::Ceil(r.y1))};
            RequireCommandActions(mSim).MoveTo(*this,NavigationGoal(area,inner),nullptr,false);
        }
        mUnknown24=1;
        return 0;
    }
    case 1: {
        auto& bp=*target->GetUnitBlueprint();
        Separation s(*mUnit,*target,bp);
        if (float(s.distance)-s.width-s.skirt-float(bp.mVendor.mOpenRange)>2) return kTaskDone;
        if (mUnit->mNavigator) mUnit->mNavigator->AbortMove(true);
        mUnknown24=2;
        [[fallthrough]];
    }
    case 2:
        return FaceTarget(*this,*target,true);
    case 3: {
        auto* vendor=target->mVendor;
        if (!vendor) throw std::logic_error("vendor command target has no vendor");
        CommandUnits users;
        users.Insert(mUnit);
        vendor->Use(users);
        mUnknown24=4;
        return kTaskDone;
    }
    default:
        return kTaskDone;
    }
}

CUnitResurrectTask* CreateResurrectTask(CCommandTask& parent,Unit* target) {
    return new CUnitResurrectTask(parent,target);
}
CUnitOpenVendorTask* CreateOpenVendorTask(CCommandTask& parent,Unit* target) {
    return new CUnitOpenVendorTask(parent,target);
}
} // namespace Moho
