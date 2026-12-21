#include "Entity.h"
#include "EntityScript.h"
#include "Sim.h"
#include "SimConsole.h"
#include "SimLog.h"
#include "Unit.h"
#include "../gpg/FloatMath.h"
#include <cmath>
#include <limits>
#include <cstring>

namespace Moho {
namespace {
float HealthBand(float hp,float inverse) {
    float value=inverse*hp*4.f;
    // FRNDINT, followed by a signed dword conversion and subtraction
    // when the rounded value was above the argument. Invalid conversions
    // yield INT_MIN. The adjustment wraps in the original register.
    float nearest=std::nearbyint(value);
    int index=nearest>=-0x1p31f && nearest<0x1p31f
        ? int(nearest):std::numeric_limits<int>::min();
    if (!(value>=nearest)) index=int(unsigned(index)-1u);
    return float(index)*.25f;
}
} // namespace

void Entity::SetHealth(float value) {
    auto& hp=mVariable.mUnknown1C;
    if (value==hp[0]) return;
    float inverse=1.f/hp[1];
    float next=HealthBand(value,inverse);
    float previous=HealthBand(hp[0],inverse);
    hp[0]=value;
    unsigned bits;
    std::memcpy(&bits,&value,4);
    SIM_Log(*mSim,"Entity[0x%08x]->SetHealth(%.1f [0x%08x])\n",mConstant.mEntity.value,
            double(value),bits);
    ScopedWeakPtr<Entity> alive(this);
    if (next!=previous) CallEntityMethod(*this,"OnHealthChanged",next,previous);
    if (alive.Get()) mDirty.MoveToTailOf(&mSim->mDirty);
}

void Entity::AdjustHealth(Entity*,float amount) {
    if (auto* unit=AsUnit();unit && unit->mUnitVariable.mUnknown04[1]) return;  // 0x79e3c0
    SIM_Log(*mSim,"Entity[0x%08x]->AdjustHealth(%.5f)\n",mConstant.mEntity.value,double(amount));
    if (amount==0) return;
    SIM_RegisterVariables();
    auto& protect=dynamic_cast<TSimConVar<bool>&>(*CSimConCommand::Find("NoDamage"));
    if (protect.Get(*mSim) && amount<0) return;
    if (mVariable.mUnknown115 && amount>0) return;
    auto& hp=mVariable.mUnknown1C;
    float value=gpg::AddOrdered(hp[0],amount);
    if (!(hp[1]>value)) value=hp[1];
    SetHealth(value<0 ? 0.f:value);
}
} // namespace Moho
