#pragma once
#include "StrategicView.h"
#include "UISceneCheckbox.h"
#include "Camera.h"

namespace Moho {
struct StrategicProjection {
    const UserSelection* selection=nullptr;
    bool gamepad=false;
    ui::SceneCheckbox checkbox;
    std::function<draw::Point2()> pointer;
    std::function<unsigned()> random;
};

// Dynamic controls have stable addresses while the clump vector reallocates.
struct StrategicMarker {
    StrategicMarker()=default;
    StrategicMarker(const StrategicMarker&)=delete;
    StrategicMarker& operator=(const StrategicMarker&)=delete;
    ui::Element box,label;                                                    // +0x10,+0x14
    bool hidden=true;                                                         // +0x30
    int displayed=0;                                                          // +0x34
    int height=0,width=0;                                                     // +0x38,+0x3c

    void Refresh(const StrategicClump&);                                      // 0xc15de0
    void Update(StrategicClump&,const draw::Camera&,const StrategicProjection&); // 0xc15990
};
} // namespace Moho
