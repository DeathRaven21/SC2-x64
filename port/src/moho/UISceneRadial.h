#pragma once
#include "UIScene.h"
#include "MauiEvent.h"

namespace Moho::ui {
class SceneTicks;

// A radial control uses the processed stick for the dead zone and the
// unfiltered sample for the angle. The two indicator IDs refer to layers
// of the same scene. Child selection indices need not be contiguous.
struct SceneRadial {
    int mode=0;
    bool retain=false;
    unsigned pointerId=0,sectorId=0;

    int selected=-1;
    int x=0,y=0,sampleX=0,sampleY=0;
    bool allowX=true;
    int sectors=8;

    static Element* Find(const Element&,int index);                             // 0xb1ec70
    Element* Current(const Element&) const;                                     // 0xb1ec40
    bool SetStick(Element&,const Scene*,SceneTicks&,int,int,int,int);            // 0xb1e900
    bool Reapply(Element&,const Scene*,SceneTicks&);                            // 0xb1eb50
    void Highlight(Element&,const Scene*,SceneTicks&) const;                    // 0xb1eb80
    bool Handle(Element&,const Scene*,SceneTicks&,const MauiEvent&);             // 0xb1e800
};
} // namespace Moho::ui
