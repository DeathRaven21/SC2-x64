#pragma once
#include "ReplayControls.h"
#include "UISceneDraw.h"

namespace Moho::ui {
class ReplayHud {
    Scene scene;
    bool ready=false;
public:
    bool Initialize(ScenePainter&,lua_State*,int width,int height);
    void Update(int tick,float fraction,int speed,bool paused,bool finished);
    void Resize(int width,int height);
    const Element* Find(const char*) const;
    bool Hit(int x,int y) const;
    const Element* Pick(int x,int y) const;
    ReplayAction Click(const Element&,unsigned button=1) const;
    bool Draw(PrimBatcher&,ScenePainter&,const ScenePainter::State&);
};
} // namespace Moho::ui
