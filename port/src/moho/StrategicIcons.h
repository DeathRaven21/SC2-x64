#pragma once
#include "gpg/Geometry.h"
#include <array>
#include <cstdint>
#include <memory>

namespace Moho {
class CD3DBatchTexture;
class IArmy;
class PrimitiveBatch;
class REntityBlueprint;
class UserEntity;
namespace draw {
struct Camera;
using IconTexture=std::shared_ptr<CD3DBatchTexture>;
struct StrategicIconSet {
    // Land, naval, air and structure, with rest and hover variants.
    std::array<IconTexture,8> generic;
    IconTexture white,pause,stunned;
};
struct StrategicIconColors {
    std::uint32_t self=~0u;
    std::array<std::uint32_t,3> alliance{{~0u,~0u,~0u}};
    std::uint32_t unidentified=~0u;
};
struct StrategicIconView {
    const Camera& camera;
    const IArmy* viewer;
    StrategicIconColors colors;
    int tick=0;
    float fraction=0;
    float scale=1,blinkRate=.6f,blinkDuration=.5f;
    bool teamColors=false;
};
struct StrategicIcon {
    const UserEntity& entity;
    const IArmy& owner;
    gpg::Vector3 position;
    IconTexture base,pause,stunned,custom;
    int lastDamageTick=0;
    bool allied=false,paused=false,isStunned=false,hideBase=false,faded=false;
};
struct StrategicIconTarget {
    virtual ~StrategicIconTarget()=default;
    virtual void BindIcon(const IconTexture&)=0;
    virtual PrimitiveBatch& IconBatch()=0;
};
IconTexture GenericIcon(const StrategicIconSet&,const UserEntity&,const REntityBlueprint&,bool hover);
IconTexture SelectIcon(const StrategicIconSet&,const UserEntity&,const REntityBlueprint&,
                       bool eligible,bool hover,bool selected);
void EmitStrategicIcon(StrategicIconTarget&,const StrategicIconView&,const StrategicIcon&);
} // namespace draw
} // namespace Moho
