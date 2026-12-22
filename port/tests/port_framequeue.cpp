#include "../src/moho/SimFrameQueue.h"
#include "../src/moho/SimChecksum.h"
#include "framequeue_fixture.h"
#include <windows.h>

namespace framequeue {
using namespace Moho;
struct Native {
    SimFrameQueue queue;
    Sim sim;
    static void CheckError() {
        SimFrameQueue q;
        try {
            q.Push(nullptr);
            Check(false);
        } catch (const std::invalid_argument& e) {
            Check(!std::strcmp(e.what(),error) && q.Empty());
        }
    }
    void History(U beat,U age) {
        U target=beat-age;
        sim.mBeat=beat;
        auto& history=SIM_Control(sim).history;
        for (U j=0;j<4;++j) history[target&127][j]=target*17+j;
        SimChecksum out{331,332,333,334};
        std::printf("%u/",unsigned(SIM_ReadChecksum(sim,target,out)));
        floats::Print(out);
    }
    U Size() {
        Check(queue.Empty()==!queue.Size());
        return U(queue.Size());
    }
    void Push(U beat) {
        auto p=std::make_unique<SimFrame>();
        Check(p->mArmyScores.empty() && !p->mBeat);
        p->mBeat=beat;
        if (beat&1) {
            p->mNewArmies.resize(1);
            auto& army=p->mNewArmies.front();
            army.mArmyName=armyName;
            army.mPlayerName="Player";
            p->mResearchDefinitions.resize(1);
        }
        queue.Push(std::move(p));
        Check(!p);
    }
    void Pop(U beat) {
        Check(queue.Front().mBeat==beat);
        auto p=queue.Pop();
        Check(p->mBeat==beat);
        if (beat&1) Check(p->mNewArmies.front().mArmyName==armyName);
        Show(beat,U(p->mNewArmies.size()),U(p->mRequestState),p->mRounds,p->mRequestSource,p->mRequestTarget);
    }
};
} // namespace framequeue
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return framequeue::Cases<framequeue::Native>(argc,argv);
}
