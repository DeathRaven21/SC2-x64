#include "../src/moho/ReplayControls.h"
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
    void ResetSpeed() { state.Apply(ReplayAction::NormalSpeed); }
};
} // namespace replayhud
int main(int argc,char** argv) { return replayhud::Run<replayhud::Native>(argc,argv); }
