#include "EntityRuntime.h"
#include "Entity.h"
#include "EntityScript.h"

namespace Moho {
void ChangeEntityLayer(Entity& entity,ELayer next) {
    auto old=entity.mVariable.mLayer;
    entity.mVariable.mLayer=next;
    if (old!=next)
        CallEntityMethod(entity,"OnLayerChange",LayerName(next),LayerName(old));
}

void MarkDestroyed(Entity& entity) {
    if (entity.mUnknown1A1) return;
    entity.mUnknown1A1=true;
    if (auto* sim=entity.mSim) {
        sim->mDestroyed.push_back(&entity);                                   // 0x762740
        entity.mDirty.MoveToTailOf(&sim->mDirty);
    }
}
} // namespace Moho
