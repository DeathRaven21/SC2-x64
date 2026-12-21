#include "StrategicIcons.h"
#include "ArmyVariableData.h"
#include "Camera.h"
#include "EntityBlueprint.h"
#include "PrimitiveBatch.h"
#include "UserUnit.h"
#include <cmath>

namespace Moho::draw {
IconTexture GenericIcon(const StrategicIconSet& set,const UserEntity& entity,
                        const REntityBlueprint& bp,bool hover) {               // 0xa60340
    unsigned first=6;
    if (bp.Query10()) {
        switch (entity.mLayer) {
        case LAYER_Land: first=0;break;
        case LAYER_Seabed: case LAYER_Sub: case LAYER_Water: first=2;break;
        case LAYER_Air: first=4;break;
        default: return set.white;
        }
    }
    return set.generic[first+hover];
}

IconTexture SelectIcon(const StrategicIconSet& set,const UserEntity& entity,
                       const REntityBlueprint& bp,bool eligible,bool hover,bool selected) { // 0xa60dc0
    if (!hover && selected && eligible) return bp.mStrategicIcons[1];
    auto* unit=dynamic_cast<const UserUnit*>(&entity);
    if (unit && !(unit->mFlags698&0x10)) return GenericIcon(set,entity,bp,hover);
    return bp.mStrategicIcons[(hover?2:0)+(selected && eligible)];
}

void EmitStrategicIcon(StrategicIconTarget& target,const StrategicIconView& view,
                       const StrategicIcon& icon) {                           // 0xa60ee0
    const auto& camera=view.camera;
    const auto p=camera.Project(icon.position,{0,camera.size.y,camera.size.x,0});
    const float x=std::floor(p.x),y=std::floor(p.y);
    auto* unit=dynamic_cast<const UserUnit*>(&icon.entity);
    bool identified=!unit || (unit->mFlags698&0x10);
    auto color=icon.owner.mVariable.mArmyColor;
    if (!identified) color=view.colors.unidentified;
    else if (view.teamColors && view.viewer)
        color=view.viewer==&icon.owner ? view.colors.self
                                      : view.colors.alliance[view.viewer->AllianceTo(&icon.owner)];

    auto emit=[&](const IconTexture& texture,std::uint32_t tint,float scale) {
        if (!texture) return;
        target.BindIcon(texture);
        const float dx=float(texture->width>>1)*scale,dy=float(texture->height>>1)*scale;
        target.IconBatch().DrawQuad({x-dx,y-dy,0},{x-dx,y+dy,0},{x+dx,y+dy,0},{x+dx,y-dy,0},tint);
    };
    if (icon.faded) color&=0x7fffffffu;
    else {
        if (unit && (unit->mFlags698&0x40))
            color=(color&0xff000000u)|((color>>1)&0x007f7f7fu);
        if (icon.allied && icon.lastDamageTick &&
            float(view.tick-icon.lastDamageTick)<view.blinkDuration*10.f &&
            std::fmod((double(view.tick)+view.fraction)*view.blinkRate,1.)>.5) return;
        if (identified) emit(icon.custom,~0u,view.scale);
    }
    if (!icon.hideBase) emit(icon.base,color,view.scale);
    if (icon.paused) emit(icon.pause,~0u,view.scale);
    if (icon.isStunned) emit(icon.stunned,~0u,1.f);
}
} // namespace Moho::draw
