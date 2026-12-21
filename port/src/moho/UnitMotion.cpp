#include "UnitMotion.h"
#include "AiTransport.h"
#include "BuildOccupancy.h"
#include "CommandTask.h"
#include "DrawMath.h"
#include "CUnitCommand.h"
#include "EntityScript.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "PhysBody.h"
#include "../gpg/FloatMath.h"
#include "RotationMath.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <stdexcept>

namespace Moho {
namespace {
const char* MotionName(VerticalMotion motion) {
    constexpr const char* names[]{"Top","Bottom","Up","Down","Hover"};         // 0x1526f00
    return unsigned(motion)<5 ? names[unsigned(motion)] : nullptr;
}

gpg::BitArray2D* Reservations(const Unit& u) {
    auto* occupancy=u.mSim ? u.mSim->mOccupancy : nullptr;
    return occupancy ? occupancy->reserved : nullptr;
}
} // namespace

void CUnitMotion::SetLaunch(const Quaternionf& orientation,gpg::Vector3 velocity) {
    auto& body=mUnit->RequireBody();
    body.mVelocity={gpg::LoadX87(velocity.x),gpg::LoadX87(velocity.y),gpg::LoadX87(velocity.z)};
    body.mRotation=Quaternionf::Load(orientation);
}

void CUnitMotion::SetHeading(gpg::Vector3 v) {
    auto* agent=mUnit->mNavigationAgent;
    if (!agent) return;
    draw::Normalize(v);
    // 0x6e0ae0 takes x first and z second. Compare before narrowing the
    // angle to the navigation agent's stored float.
    double heading=draw::Atan2(v.x,v.z);
    if (agent->mHeading==heading) return;
    agent->mHeading=float(heading);
    agent->mFacingX=v.x;
    agent->mFacingZ=v.z;
}

void CUnitMotion::SetVerticalMotion(VerticalMotion next) {
    if (mVertical==next) return;
    auto before=mVertical;
    mVertical=next;
    CallEntityMethod(*mUnit,"OnMotionVertEventChange",MotionName(next),MotionName(before));
}

void CUnitMotion::ChangeLayer(ELayer layer) {
    mUnknown90=true;
    auto current=mUnit->mVariable.mLayer;
    bool rise=(current==LAYER_Land && layer==LAYER_Air) ||
              (current==LAYER_Sub && layer==LAYER_Water) ||
              (current==LAYER_Seabed && (layer==LAYER_Air || layer==LAYER_Water || layer==LAYER_Sub)) ||
              (current==LAYER_Water && layer==LAYER_Air);
    bool dive=(current==LAYER_Water && (layer==LAYER_Seabed || layer==LAYER_Sub)) ||
              (current==LAYER_Air && (layer==LAYER_Land || layer==LAYER_Seabed ||
                                       layer==LAYER_Sub || layer==LAYER_Water));
    if (rise || dive) {
        mUnit->mUnitVariable.mUnknown20|=1LL<<(rise?UNITSTATE_MovingUp:UNITSTATE_MovingDown);
        SetVerticalMotion(rise ? VerticalMotion::Up : VerticalMotion::Down);
    }
    mTargetLayer=layer;
}

void ReserveCommandArea(Unit& unit,gpg::Rect2i area,bool flag) {
    auto* bits=Reservations(unit);
    if (!bits) throw std::logic_error("command area reservation grid unavailable");
    ReleaseCommandArea(unit);
    unit.mReservedArea=area;
    BuildOccupancy::Fill(*bits,area,true);
    unit.mUnknown9B3=flag;
}

void ReleaseCommandArea(Unit& unit) {
    // Equality is tested in coarse spatial cells, so small rectangles in
    // the first four cells of each axis compare equal to the zero rectangle.
    if (SpatialArea::FromRect(unit.mReservedArea)==SpatialArea::FromRect(gpg::Rect2i{})) return;
    if (auto* bits=Reservations(unit)) BuildOccupancy::Fill(*bits,unit.mReservedArea,false);
    unit.mReservedArea={};
}

CCommandTask* ChangeLayerCommand(CCommandTask& task,const NavigationGoal& goal) {
    task.mUnit->mUnitMotion->ChangeLayer(goal.layer);
    return nullptr;
}

CCommandTask* TeleportCommand(CCommandTask& task,const SCommandTarget& target) {
    auto& unit=*task.mUnit;
    float cooldown=unit.GetUnitBlueprint()->mGeneral.mTeleportCooldown;
    if (cooldown>0) {
        auto& previous=unit.mUnitVariable.mUnknown04[4];                       // +0x30c
        unsigned now=unsigned(unit.mSim->mTick);
        if (previous) {
            // The x87 conversion truncates to a signed qword then compares
            // its low 32 bits as an unsigned tick, including wraparound.
            double ready=double(unsigned(previous))+double(cooldown)*10;
            unsigned tick=ready<0x1p63 ? unsigned(std::int64_t(ready)) : 0;
            if (tick>now) return nullptr;
        }
        if (unit.mTransport->Teleport(target.Position(false))) previous=int(now);
    } else {
        unit.mTransport->Teleport(target.Position(false));
    }
    return nullptr;
}
} // namespace Moho
