#include "scoreboard_native.h"
namespace scoreboard {
struct CountersNative : Native {
    void Configure() {
        host.hasVoice=HasVoice;
        host.muted=MutedState;
        host.setMuted=SetMuted;
        host.requestBet=Bet;
        host.connectionStats=[](unsigned id,float& latency,int& speed) {
            if (!trial.Online(id) || !trial.Connected(id)) return false;
            latency=trial.Latency(id);
            speed=trial.Speed(id);
            return true;
        };
        for (U j=0;j<trial.Rows();++j) {
            armies[j].mVariable.mUnknown160=trial.Eliminated(j);
            auto& mic=nodes[j*Stride+Mic];
            mic.selectionIndex=int(j);
            mic.parent=nodes+j*Stride+Group;
        }
        start.localIndex=0;
        frames.betsEnabled=trial.CanBet();
        frames.request={trial.Request(),trial.Source(),trial.Rounds(),255};
        selection.allowFocusChange=trial.FreeFocus();
    }
    void Tick(float dt) { board->Update(dt); }
    void Speak(U id) { Check(bool(speaker));speaker(id); }
    void Clock() {
        std::printf(" tick%x.%u",Bits(board->elapsed),U(board->timers.size()));
        for (auto& [k,v]:board->timers) std::printf(" %d=%x",k,Bits(v));
    }
};
} // namespace scoreboard
int main(int argc,char** argv) {
    return scoreboard::Run<scoreboard::CountersNative,scoreboard::Counters>(argc,argv);
}
