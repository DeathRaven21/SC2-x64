#include "../src/moho/ReplayHud.h"
#include "ClientManager.h"
#include "UserWorldInput.h"
#include "SimDriver.h"
#include "replayhud_fixture.h"
namespace replayhud {
using namespace Moho::ui;
struct Observer final : Moho::CClientManagerImpl {
    Moho::CMarshaller send{*this};
    Moho::CSimDriver driver{send};
    Moho::UserCommandDB db{255};
    Moho::SimConsoleContext view;
    Moho::UserOrderContext orders{driver,db,view};
    Moho::UserWorldView world{orders};
    Moho::WorldOrderServices services;
    Moho::UserUnit control;
    Moho::UserWorldInput input{world,services,control};
    Observer():CClientManagerImpl(0,0,false) { input.pad.thirdActive=true; }
    void Broadcast(const Moho::CMessage&) override { std::abort(); }
    void EjectOthers() override { std::abort(); }
};
struct Native {
    Observer observer;
    ReplayControls state;
    Element elements[9];
    ReplayHud panel;
    Native() { Initialize(panel,elements); }
    void Set(int requested) {
        state.speed=ReplayControls::Limit(requested);
        std::printf("s%d ",state.speed);
    }
    void Update(const Case& c,bool done) {
        state.ended=done;
        panel.Update(c.tick,c.fraction,state.speed,state.paused,done);
        auto clock=panel.Find("label_clock")->style.text.c_str();
        auto speed=panel.Find("label_speed_val")->style.text.c_str();
        if (!done) std::printf("%s %s ",clock,speed);
        else std::printf("finish %u %u %u %u %u %u %u %u %s %s %d ",
                         panel.Find("b_end")->visible,panel.Find("b_end_lit")->visible,
                         panel.Find("b_pause")->enabled,panel.Find("b_speed_plus")->enabled,
                         panel.Find("b_speed_minus")->enabled,panel.Find("b_play")->enabled,
                         panel.Find("b_play")->visible,panel.Find("b_pause")->visible,
                         clock,speed,panel.DisplayedSpeed());
    }
    void Click(unsigned index,U key) {
        constexpr ReplayAction command[]={ReplayAction::Pause,ReplayAction::End,
                                          ReplayAction::SpeedUp,ReplayAction::SpeedDown};
        state.ended=false;
        state.Apply(command[index],key);
        std::printf("%d %d %d %d ",state.speed,state.PlayVisible(),state.PauseVisible(),state.ended);
    }
    void Toggle(PauseCase c) {
        auto& input=observer.input;
        input.pause.blocked=c.Blocked();
        input.pad.thirdBlock=c.Depth()!=0;
        input.pause.depth=c.Depth();
        panel.Update(0,0,0,c.Play(),false);
        Check(panel.TogglePause(input));
        panel.Update(0,0,0,false);
        PauseState(c,panel.Paused(),panel.Find("b_play")->visible,panel.Find("b_pause")->visible,
                   input.pause.depth,input.pad.thirdBlock);
    }
    static void State(const ReplayHud& hud) {
        std::printf("%d %d %d %d %d ",!!hud.Panel(),hud.Shown(),hud.Paused(),
                    hud.Finished(),hud.DisplayedSpeed());
    }
    static void Initialize(ReplayHud& hud,Element (&controls)[9]) {
        Scene layer;
        unsigned k=0;
        for (auto name:{"g_hud_replay","label_speed_val","label_clock","b_play","b_pause",
                       "b_speed_plus","b_speed_minus","b_end","b_end_lit"}) {
            auto& e=controls[k];
            e.name=name;
            if (k>=3) {
                constexpr unsigned index[]={0,0,2,3,1,1};
                e.kind=Kind::Button;
                e.events[22].push_back({buttons[index[k-3]],""});
            }
            layer.AddLayer(e);
            ++k;
        }
        Check(hud.Initialize(std::move(layer)));
    }
    void Life(int i) {
        std::printf("life %d ",i);
        Element controls[9];
        ReplayHud hud;
        State(hud);
        Initialize(hud,controls);
        hud.Update(0,0,i%21-10,i&1,false);
        if (i&2) hud.Update(0,0,i%21-10,i&1,true);
        State(hud);
        std::optional<bool> replay;
        if (i/8%3!=2) replay=i/8%3==1;
        hud.Shutdown(i&4,replay,
            [](const char* name){std::printf("drop:%s ",name);},
            [](const char* name){std::printf("remove:%s ",name);});
        State(hud);
        std::puts("");
    }
    void ResetSpeed() { state.Apply(ReplayAction::NormalSpeed); }
};
} // namespace replayhud
int main(int argc,char** argv) { return replayhud::Run<replayhud::Native>(argc,argv); }
