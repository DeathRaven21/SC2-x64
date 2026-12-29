#include "ReplayHud.h"
#include "UserWorldInput.h"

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
    return painter.Load(scene,L,"hud_replay",w,h) && Attach();
}

bool ReplayHud::Initialize(Scene&& loaded) {
    ready=false;
    scene=std::move(loaded);
    return Attach();
}

bool ReplayHud::Attach() {
    for (auto name:{"g_hud_replay","label_speed_val","label_clock"})
        if (!scene.Find(name)) return false;
    for (auto name:{"b_play","b_pause","b_speed_plus","b_speed_minus","b_end","b_end_lit"}) {
        auto* e=scene.Find(name);
        if (!e || Binding(*e)==ReplayAction::None) return false;
    }
    ready=shown=true;
    Update(0,0,0,false,false);
    return true;
}

// 0xbf79c0. The alias is released after all four action bindings. The
// completion flag persists until the next initialization.
void ReplayHud::Shutdown(bool controller,std::optional<bool> replay,
                         const Release& unbind,const Release& remove) {
    if (controller || (replay && !*replay)) return;
    if (unbind) for (auto name:{"ReplayPause","ReplayEnd","ReplaySpeedUp","ReplaySpeedDown"})
        unbind(name);
    if (remove) remove("replay_controls");
    scene=Scene{};
    ready=shown=paused=false;
    displayedSpeed=-1;
}

void ReplayHud::SetPauseButton(bool state) {
    paused=state;
    scene.Find("b_play")->SetVisible(paused);
    scene.Find("b_pause")->SetVisible(!paused);
}

bool ReplayHud::TogglePause(UserWorldInput& input) {
    if (!ready || finished) return false;
    // 0xbf7dd0 changes the button even when the session blocks the request
    // or a separate pause owner still holds the simulation.
    if (paused) input.RequestResume();
    else input.RequestPause();
    SetPauseButton(!paused);
    return true;
}

void ReplayHud::Update(int tick,float fraction,int speed,bool isPaused,bool done) {
    if (ready && !done) SetPauseButton(isPaused);
    Update(tick,fraction,speed,done);
}

void ReplayHud::Update(int tick,float fraction,int speed,bool done) {
    if (!ready) return;
    finished=done;
    ReplayControls status{paused,finished,speed};
    scene.Find("b_end")->SetVisible(status.EndVisible());
    scene.Find("b_end_lit")->SetVisible(status.EndLitVisible());
    for (auto name:{"b_pause","b_speed_plus","b_speed_minus"})
        scene.Find(name)->enabled=status.CanChangeTime();
    // 0xbf7a70 leaves Play and both labels at their last active values.
    // The final frame's full interpolation fraction is for drawing only.
    if (done) return;
    displayedSpeed=speed;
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
const Element* ReplayHud::Hover(int x,int y) const {
    if (!ready) return nullptr;
    const auto& layers=scene.Layers();
    for (auto it=layers.rbegin();it!=layers.rend();++it) {
        auto* e=*it;
        if (e->kind==Kind::Button && !e->skipHit && e->Hit(x,y)) return e;
    }
    return nullptr;
}
const Element* ReplayHud::Pick(int x,int y) const {
    const auto* button=Hover(x,y);
    return button && button->enabled ? button : nullptr;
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
