#include "ProjectileIcons.h"
#include "BatchTexture.h"
#include "Camera.h"
#include "EntityCategory.h"
#include "GameRules.h"
#include "PrimitiveBatch.h"
#include "ProjectileBlueprint.h"
#include "UserFrame.h"
#include "UserMeshSight.h"

namespace Moho::draw {

unsigned ProjectileIcons::Glow(float elapsed,const ProjectileIndicatorSettings& settings) {
    // The clock advances once per textured marker, and wraps on the next
    // marker after passing the period. The low byte supplies the alpha.
    phase=phase>settings.glowPeriod ? 0 : phase+elapsed;
    float half=settings.glowPeriod*.5f;
    bool falling=phase>half;
    float from=falling ? settings.glowMax:settings.glowMin;
    float to=falling ? settings.glowMin:settings.glowMax;
    float alpha=((to-from)/half*(falling ? phase-half:phase)+from)*255.f;
    // cvttss2si has a zero low byte for nonfinite and out-of-range input.
    return alpha>=-2147483648.f && alpha<2147483648.f ? unsigned(int(alpha))<<24 : 0;
}

unsigned ProjectileIcons::Draw(ProjectileIndicatorTarget& target,UserFrameReceiver& frame,
                               const UserOrderContext& orders,const Camera& camera,
                               float distance,float fraction,float elapsed,
                               const ProjectileIndicatorSettings& settings) {
    if (settings.lod>distance || !orders.rules) return 0;
    BeginProjectileIndicators(target,camera);
    const auto& category=orders.rules->LookupCategory("PROJECTILE");
    UserMeshSight sight{frame.Player(),frame.FocusArmy(),frame.localArmy,frame.fogOfWar};
    auto* focus=frame.Player().Army(frame.FocusArmy());
    gpg::fastvector_n<void*,1024> entities;
    frame.Scene().QueryView(0x400,camera,nullptr,entities);
    auto& batch=target.Queue();
    unsigned drawn=0;
    for (auto* item:entities) {
        auto* entity=static_cast<UserEntity*>(item);
        if (!entity || entity->mDead || (entity->mId.value>>28)!=1) continue;
        auto* bp=dynamic_cast<const RProjectileBlueprint*>(entity->mBlueprint);
        if (!bp || !category.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) continue;
        const auto position=frame.Interpolate(*entity,fraction).position;
        auto* owner=frame.Player().Army((entity->mId.value>>20)&255);
        if (!bp->mDisplay.mStrategicIconIgnoreIntel && focus &&
            (!owner || !focus->IsAlly(owner->mConstant.mIndex))) {
            unsigned mask=(unsigned(entity->mLayer)&6) ? 2:1;
            if (!sight.VisibleAt(*focus,position,mask)) continue;
        }
        const auto& name=bp->mStrategicIconName.mName;
        IconTexture texture;
        float dx,dy;
        if (!name.empty()) {
            if (!settings.icons) continue;
            texture=target.File(name.c_str());
            if (!texture) continue;
            dx=float(texture->width>>1);
            dy=float(texture->height>>1);
            if (settings.glow) {
                batch.Flush();
                target.Select("TAlphaBlendLinearSampleNoDepth");
            }
        } else {
            if (!owner) continue;
            texture=target.Solid(settings.yellow ? 0xffffff00u : owner->mVariable.mArmyColor);
            if (!texture) continue;
            dx=dy=bp->mDisplay.mStrategicIconSize*.5f;
        }
        target.Bind(texture);
        const auto screen=ProjectilePosition(camera,position);
        const float x=screen.x,y=screen.y;
        auto draw=[&](unsigned color) {
            batch.DrawQuad({{x-dx,y-dy,1},color,{0,1}},{{x-dx,y+dy,1},color,{0,0}},
                           {{x+dx,y+dy,1},color,{1,0}},{{x+dx,y-dy,1},color,{1,1}});
        };
        draw(~0u);
        ++drawn;
        if (!name.empty() && settings.glow) {
            batch.Flush();
            target.Select("TCommandGlow");
            draw(Glow(elapsed,settings));
            batch.Flush();
        }
    }
    batch.Flush();
    return drawn;
}
} // namespace Moho::draw
