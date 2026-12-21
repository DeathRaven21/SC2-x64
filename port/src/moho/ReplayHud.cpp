#include "ReplayHud.h"

namespace Moho::ui {
namespace {
ReplayAction Binding(const Element& e) {
    auto it=e.events.find(22);
    if (it!=e.events.end()) for (const auto& a:it->second) {
        if (a.name=="ReplayPause") return ReplayAction::Pause;
        if (a.name=="ReplayEnd") return ReplayAction::End;
        if (a.name=="ReplaySpeedUp") return ReplayAction::SpeedUp;
        if (a.name=="ReplaySpeedDown") return ReplayAction::SpeedDown;
    }
    return ReplayAction::None;
}
}

bool ReplayHud::Initialize(ScenePainter& painter,lua_State* L,int w,int h) {
    ready=false;
    if (!painter.Load(scene,L,"hud_replay",w,h)) return false;
    for (auto name:{"g_hud_replay","label_speed_val","label_clock"})
        if (!scene.Find(name)) return false;
    for (auto name:{"b_play","b_pause","b_speed_plus","b_speed_minus","b_end","b_end_lit"}) {
        auto* e=scene.Find(name);
        if (!e || Binding(*e)==ReplayAction::None) return false;
    }
    ready=true;
    Update(0,0,0,false,false);
    return true;
}

void ReplayHud::Update(int tick,float fraction,int speed,bool paused,bool finished) {
    if (!ready) return;
    ReplayControls status{paused,finished,speed};
    scene.Find("b_end")->SetVisible(status.EndVisible());
    scene.Find("b_end_lit")->SetVisible(status.EndLitVisible());
    scene.Find("b_play")->SetVisible(status.PlayVisible());
    scene.Find("b_pause")->SetVisible(status.PauseVisible());
    for (auto name:{"b_pause","b_play","b_speed_plus","b_speed_minus"})
        scene.Find(name)->enabled=status.CanChangeTime();
    scene.Find("label_speed_val")->style.text=status.SpeedText();
    scene.Find("label_clock")->style.text=ReplayControls::Clock(tick,fraction);
}
void ReplayHud::Resize(int w,int h) { if (ready) scene.Arrange(w,h); }
const Element* ReplayHud::Find(const char* name) const {
    return ready && name ? scene.Find(name) : nullptr;
}
bool ReplayHud::Hit(int x,int y) const {
    auto* panel=Find("g_hud_replay");
    return panel && panel->Hit(x,y);
}
const Element* ReplayHud::Pick(int x,int y) const {
    if (!ready) return nullptr;
    const auto& layers=scene.Layers();
    for (auto it=layers.rbegin();it!=layers.rend();++it) {
        auto* e=*it;
        if (e->kind==Kind::Button && !e->skipHit && e->enabled && e->Hit(x,y)) return e;
    }
    return nullptr;
}
ReplayAction ReplayHud::Click(const Element& e,unsigned button) const {
    if (!ready || button!=1 || e.kind!=Kind::Button || !e.enabled || !e.visible ||
        scene.Find(e.name.c_str())!=&e) return ReplayAction::None;
    return Binding(e);
}
bool ReplayHud::Draw(PrimBatcher& batch,ScenePainter& painter,const ScenePainter::State& state) {
    return ready && painter.Draw(batch,scene,state);
}
} // namespace Moho::ui
