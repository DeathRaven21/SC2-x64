#include "UISceneRadial.h"
#include "UISceneTicks.h"
#include "UISceneRadio.h"
#include <algorithm>
#include <cmath>

namespace Moho::ui {
namespace {
void Hide(const Scene* scene,unsigned id) {
    if (scene && id) if (auto* e=scene->Find(id);e && e->visible) e->SetVisible(false);
}
void Rotate(const Scene* scene,unsigned id,float angle) {
    if (scene && id) if (auto* e=scene->Find(id)) {
        e->SetVisible(true);
        e->rotation=angle;
    }
}
void Send(SceneTicks& ticks,Element& item,int type) {
    MauiEvent event;
    event.type=EMauiEventType(type);
    event.x=event.y=-1;
    ticks.Dispatch(item,event);
}
} // namespace

Element* SceneRadial::Find(const Element& group,int index) {
    return SceneRadio::Find(group,index);
}
Element* SceneRadial::Current(const Element& group) const { return Find(group,selected); }

bool SceneRadial::SetStick(Element& group,const Scene* scene,SceneTicks& ticks,
                           int dx,int dy,int sx,int sy) {
    x=dx;y=dy;sampleX=sx;sampleY=sy;
    if (mode!=3) return false;
    if (dx>-0x1ea9 && dx<0x1ea9 && dy>-0x1ea9 && dy<0x1ea9) {
        Hide(scene,pointerId);
        if (!retain) {
            Hide(scene,sectorId);
            if (auto* item=Current(group)) Send(ticks,*item,23);
            selected=-1;
        }
        return false;
    }
    if (sectors<=0) return false;
    int previous=selected;
    // The PC stores FPATAN to a float before adding the half-sector offset.
    // Negation takes place in integer registers, including when sy is zero.
    constexpr float pi=3.1415927410125732f;
    const float angle=float(std::atan2(double(int(0u-unsigned(sy))),double(sx)));
    const float width=2*pi/float(sectors);
    const float index=(width*.5f+angle+pi)/width;
    selected=index<0x1p31f?int(index):INT32_MIN;
    // A wheel with extra sectors widens the fourth boundary. It still
    // addresses the eight original child indices, including wrap to zero.
    if (selected>=4) selected=std::max(4,selected-sectors+8);
    if (selected==8) selected=0;
    Rotate(scene,pointerId,angle);
    Rotate(scene,sectorId,float(selected)*width+pi);
    if (previous==selected) return false;
    if (auto* item=Find(group,previous)) Send(ticks,*item,23);
    if (auto* item=Current(group)) {
        Send(ticks,*item,21);
        return true;
    }
    return false;
}

bool SceneRadial::Reapply(Element& group,const Scene* scene,SceneTicks& ticks) {
    return SetStick(group,scene,ticks,x,y,sampleX,sampleY);
}

void SceneRadial::Highlight(Element& group,const Scene* scene,SceneTicks& ticks) const {
    if (auto* item=Current(group)) Send(ticks,*item,21);
    else Hide(scene,sectorId);
}

bool SceneRadial::Handle(Element& group,const Scene* scene,SceneTicks& ticks,const MauiEvent& event) {
    if (mode!=0) {
        if (event.type==MET_JoystickAnalogMotion && event.axis==EMJA_LeftThumbstick)
            SetStick(group,scene,ticks,event.joystickX,event.joystickY,event.sampleX,event.sampleY);
        else if (event.button==EMJB_A || (event.button==EMJB_X && allowX)) {
            if (auto* item=Current(group)) {
                const bool press=event.type==MET_JoystickButtonPress;
                const bool release=event.type==MET_JoystickButtonRelease;
                if (press || (release && (item->kind!=Kind::Button || item->enabled))) {
                    auto translated=event;
                    translated.type=press?MET_ButtonPress:EMauiEventType(22);
                    ticks.Dispatch(*item,translated);
                    return true;
                }
            }
        }
    }
    return group.Dispatch(event,ticks.actions);
}
} // namespace Moho::ui
