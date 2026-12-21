#include "EntityRuntime.h"
#include "EntityScript.h"
#include "Prop.h"
#include "Sim.h"

namespace Moho {
float Entity::AdjustProgress(float amount) {
    if (amount==0) return 0;
    const auto& hp=mVariable.mUnknown1C;
    auto& progress=mVariable.mUnknown64;
    float old=progress,next=old+amount;
    if (!(next<1.f)) next=1.f;
    if (next<0.f) next=0.f;
    if (amount>0) {
        float fraction=hp[0]/hp[1];
        if (fraction>next) next=fraction;
    }
    progress=next;
    return progress-old;
}

float Prop::Materialize(float amount) {
    if (amount==0) return 0;
    mDirty.MoveToTailOf(&mSim->mDirty);
    float delta=AdjustProgress(amount);
    ScopedWeakPtr<Entity> alive(this);
    CallEntityMethod(*this,"BeingReclaimed");
    if (alive.Get() && mVariable.mUnknown64==0 && amount<0) {
        CallEntityMethod(*this,"OnReclaimed");
        if (alive.Get()) {
            mKilled=true;
            MarkDestroyed(*this);
        }
    }
    return delta;
}
} // namespace Moho
