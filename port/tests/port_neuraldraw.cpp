#include "neuraldraw_fixture.h"
#include "../src/moho/NeuralDebug.h"
#include "../src/moho/NeuralNetwork.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/Sim.h"

namespace neuraldraw {
using namespace Moho;
struct Native {
    Sim sim;
    CRandomStream random{10};
    CAiBrain brain;
    NeuralNetwork* first=nullptr;
    Native() { sim.mRandom=&random;brain.mSim=&sim; }
    void Text(float x,float y,const std::string& name,int size,U color) {
        draw::AddScreenText(sim.PendingDraw(),{x,y},name.c_str(),size,color);
    }
    void Add(U i,const std::string& name,const std::vector<float>& errors) {
        auto& net=brain.AddNeuralNetwork(name,2,2,int(errors.size()));
        net.mOutput.mMeanErrors=errors;
        if (!i) first=&net;
    }
    void All() { DrawNetworkErrors(brain); }
    void Column(int i) { DrawNetworkErrors(*first,i); }
    void Dump() {
        auto& list=sim.PendingDraw().screenText;
        for (auto& item:list) {
            Record(Bits(item.origin.x),Bits(item.origin.y),item.text.c_str(),item.height,item.color);
            item.text.clear();
            Check(item.text.empty());
        }
        list.clear();
    }
};
} // namespace neuraldraw
int main(int argc,char** argv) { return neuraldraw::Run<neuraldraw::Native>(argc,argv); }