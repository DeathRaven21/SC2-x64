#include "ainets_fixture.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/Sim.h"
#include <windows.h>

namespace neural {
using namespace Moho;
struct Owned {
    CRandomStream rng{91286};
    Sim sim;
    CAiBrain brain;
    Owned() {
        sim.mRandom=&rng;
        brain.mSim=&sim;
    }
    void Change(const char* key,U nIn,U nHidden,U nOut,bool remove) {
        auto* old=brain.FindNeuralNetwork(key);
        Print(unsigned(old!=nullptr));
        if (remove) {
            brain.RemoveNeuralNetwork(key);
            Check(!brain.FindNeuralNetwork(key));
        } else {
            auto& net=brain.AddNeuralNetwork(key,nIn,nHidden,nOut);
            Check((!old || &net==old) && net.mName==key && net.mSim==&sim);
            Check(brain.FindNeuralNetwork(key)==&net);
        }
    }
    void State() {
        auto& map=brain.mSkirmish->mNetworks;
        Print(unsigned(map.size()));
        Print(rng.mTwister.mIndex);
        for (auto& [name,net]:map) {
            std::printf("[%s]",name.c_str());
            Print(net->mInput.mNodes);
            Print(net->mHidden.mNodes);
            Print(net->mOutput.mNodes);
            Print(net->mHidden.mBiasWeights.front());
        }
    }
};
} // namespace neural

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return neural::TestBrain<neural::Owned>(argc,argv);
}
