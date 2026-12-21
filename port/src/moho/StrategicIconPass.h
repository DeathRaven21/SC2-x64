#pragma once
#include "StrategicIconState.h"
#include <functional>

namespace Moho {
class UserFrameReceiver;
class UserOrderContext;
namespace draw {
struct StrategicIconSettings {
    bool enabled=true,nisEnabled=true,always=false,useZoom=true;
    float blinkRate=.6f,blinkDuration=.5f,scale=1,zoomDistance=320;
    bool clumpingIcons=true;
    float clumpingAlpha=.6f;
};
inline StrategicIconSettings defaultStrategicIcons;

struct StrategicIconFrame {
    const Camera& camera;
    gpg::Vector3 focus;
    unsigned army;
    float fraction;
    bool teamColors=false;
    float distance=0,maximumDistance=0;
    std::function<int(const UserEntity&)> lastDamageTick;                      // UserEntity +0x40
};
struct StrategicIconPassTarget {
    virtual ~StrategicIconPassTarget()=default;
    virtual PrimitiveBatch& Queue()=0;
    virtual void Select(const char*)=0;
    virtual void Emit(const StrategicIconView&,const StrategicIcon&)=0;
};
unsigned DrawStrategicIcons(StrategicIconPassTarget&,StrategicIconState&,UserFrameReceiver&,
                            const UserOrderContext&,const StrategicIconFrame&,
                            const std::vector<UserEntity*>& visible,const StrategicIconSettings&);
} // namespace draw
} // namespace Moho
