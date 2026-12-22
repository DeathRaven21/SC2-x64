#include "../src/moho/ReplayHud.h"
#include "replayhud_fixture.h"
namespace replayhud {
using namespace Moho::ui;
struct Native {
    ReplayControls state;
    void Set(int requested) {
        state.speed=ReplayControls::Limit(requested);
        std::printf("s%d ",state.speed);
    }
    void Update(const Case& c,bool done) {
        state.ended=done;
        if (!done)
            std::printf("%s %s ",ReplayControls::Clock(c.tick,c.fraction).c_str(),state.SpeedText().c_str());
        else std::printf("finish %u %u %u %u %u ",state.EndVisible(),state.EndLitVisible(),
                         state.CanChangeTime(),state.CanChangeTime(),state.CanChangeTime());
    }
    void Click(unsigned index,U key) {
        constexpr ReplayAction command[]={ReplayAction::Pause,ReplayAction::End,
                                          ReplayAction::SpeedUp,ReplayAction::SpeedDown};
        state.ended=false;
        state.Apply(command[index],key);
        std::printf("%d %d %d %d ",state.speed,state.PlayVisible(),state.PauseVisible(),state.ended);
    }
    static void State(const ReplayHud& hud) {
        std::printf("%d %d %d %d %d ",!!hud.Panel(),hud.Shown(),hud.Paused(),
                    hud.Finished(),hud.DisplayedSpeed());
    }
    void Life(int i) {
        std::printf("life %d ",i);
        Element controls[9];
        Scene layer;
        ReplayHud hud;
        State(hud);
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
