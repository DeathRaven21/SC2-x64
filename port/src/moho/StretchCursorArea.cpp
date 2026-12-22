#include "StretchCursor.h"
#include "WorldViewPad.h"

namespace Moho {
std::array<float,4> UIReticleManager::PaintColor(unsigned color) {
    constexpr float scale=.003921f;                                          // 0x13b6650
    return {float((color>>16)&255)*scale,float((color>>8)&255)*scale,
            float(color&255)*scale,float(color>>24)*scale};
}

void UIReticleManager::SetArea(int request) {
    const bool accept=host.controller?host.input.a:request==1;
    const bool attackDown=host.controller?host.input.x:request==2;
    const bool additive=host.controller?host.input.trigger>50:host.input.shift;
    auto* world=host.world;
    int mode=0;
    if (request==1 && accept) {
        paint.color=PaintColor(paint.selectColor);
        if (!additive && world) world->Orders().Select({},true);
        mode=1;
    } else if (request==2 && attackDown && world) {
        auto selected=world->Orders().Selected();
        bool canAttack=false;
        for (auto& entry:selected) {
            auto* entity=entry.second.Get();
            auto* unit=entity?entity->ToUserUnit():nullptr;
            if (unit && (unit->mUnitVariable.mAttributes.mCommandCaps&RULEUCC_Attack))
                canAttack=true;
        }
        if (canAttack) {
            if (!additive) painted.clear();
            paint.color=PaintColor(paint.attackColor);
            mode=2;
        }
    }
    if (world) {
        world->Orders().SetHighlighted({});
        world->areaSelection=mode!=0;
        world->pad.areaMode=mode;
    }
    areaMode=WorldViewPad::held=mode;
}
} // namespace Moho
