#include "EntityMotor.h"
#include "AimMath.h"
#include "EntityBlueprint.h"
#include "HeightMap.h"
#include "InstanceCounter.h"
#include "LuaVectorMath.h"
#include "STIMap.h"
#include "SimConsole.h"
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter falling{"class Moho::MotorFallDown"};                         // 0x784190
InstanceCounter sinking{"class Moho::MotorSinkAway"};                         // 0x7853b0
constexpr float halfPi=1.570796326794896619f;

float Factor(Sim& sim,const char* name) {
    SIM_RegisterVariables();
    auto* command=CSimConCommand::Find(name);
    if (!command || !command->AsVariable()) throw std::logic_error("missing tree motion variable");
    return *static_cast<float*>(command->AsVariable()->Instance(sim).Value());
}
} // namespace

MotorFallDown::MotorFallDown() { falling.Update(1); }
MotorFallDown::~MotorFallDown() { falling.Update(-1); }
int MotorFallDown::InstanceCount() { return falling.Update(0); }

void MotorFallDown::Push(gpg::Vector3 direction,float strength,bool uproot) {
    if (!mUprooted) {
        mHeading=float(draw::Heading(direction));
        mUprooted=uproot;
    }
    mSpeed+=strength;
}

void MotorFallDown::Tick(Entity& entity) {
    auto& sim=*entity.mSim;
    if (mUprooted) {
        mSpeed=Factor(sim,"tree_AccelFactor")*mAngle+mSpeed;
        mAngle=mSpeed+mAngle;
    } else {
        mSpeed-=mAngle*Factor(sim,"tree_SpringFactor");
        mAngle=mSpeed+mAngle;
        mSpeed=(1-Factor(sim,"tree_DampFactor"))*mSpeed;
    }
    if (mAngle<0) {
        mAngle=-mAngle;
        mSpeed=-mSpeed;
        mHeading=draw::WrapAngle(mHeading+2*halfPi);
    }
    if (mAngle>halfPi) {
        mAngle=halfPi;
        mSpeed=0;
    }
    auto pose=entity.mVariable.mTransform28;
    auto up=draw::RotateY(pose.rotation);
    auto target=draw::Direction(mHeading,mAngle-halfPi);
    auto correction=draw::AlignDirections(up,target);
    if (!(std::fabs(std::fabs(correction.w)-1)>0.0001f)) return;
    if (mUprooted && mAngle>halfPi*.5f) {
        auto& p=pose.position;
        float ground=float(sim.mMap->Heights().View().Sample(p.x,p.z));
        double y=double(entity.mConstant.mBlueprint->mSizeX)*Factor(sim,"tree_UprootFactor")+ground;
        p.y=float((y-p.y)*(double(mAngle)-halfPi*.5f)*1.2732394933700562f+p.y);
    }
    // The inlined product adds d.x*q.w before d.w*q.x, likewise for Y and Z.
    // Outside that order the rounding difference accumulates on later ticks.
    const auto& d=correction;
    const auto& q=pose.rotation;
    pose.rotation={d.w*q.w-d.x*q.x-d.y*q.y-d.z*q.z,
                   d.y*q.z+d.x*q.w+d.w*q.x-d.z*q.y,
                   d.z*q.x+d.y*q.w+d.w*q.y-d.x*q.z,
                   d.x*q.y+d.z*q.w+d.w*q.z-d.y*q.x};
    draw::Normalize(pose.rotation);
    entity.SetPending(pose,1);
}

MotorSinkAway::MotorSinkAway() { sinking.Update(1); }
MotorSinkAway::~MotorSinkAway() { sinking.Update(-1); }
int MotorSinkAway::InstanceCount() { return sinking.Update(0); }

void MotorSinkAway::Tick(Entity& entity) {
    auto pose=entity.mVariable.mTransform28;
    pose.position.y=mSpeed*.1f+pose.position.y;
    entity.SetPending(pose,1);
}
} // namespace Moho
