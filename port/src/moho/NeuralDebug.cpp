#include "NeuralDebug.h"
#include "AiBrainSkirmishState.h"
#include "CAiBrain.h"
#include "Sim.h"
#include "gpg/Str.h"
#include <cmath>

namespace Moho {

void draw::AddScreenText(DebugDraw& draw,Point2 origin,const char* text,int height,
                         DebugDraw::Color color) {
    draw.screenText.push_back({origin,text,height,color});
}

void DrawNetworkErrors(const NeuralNetwork& network,int column) {
    if (!network.mSim) return;
    auto& target=network.mSim->PendingDraw();
    float x=10.f+float(column)*200.f;
    auto title=gpg::STR_Printf("******** %s ********",network.mName.c_str());
    draw::AddScreenText(target,{x,350},title.c_str(),14,0xffffffff);
    // Output layer +0x64 holds the rolling errors, distinct from the
    // instantaneous outputs and the latest training errors.
    auto& layer=network.mOutput;
    float y=364;
    for (int i=0;i<layer.mNodes;++i) {
        float error=i<int(layer.mMeanErrors.size()) ? layer.mMeanErrors[i]:0.f;
        // The original sprintf rounds exact decimal ties away from zero.
        // A float times 10000 is exactly representable in a double.
        double shown=std::round(double(error)*10000.)/10000.;
        auto text=gpg::STR_Printf("%i: %1.4f",i,shown);
        unsigned color=error>=.05f || error<=-.05f ? 0xffffae00:0xffffffff;
        draw::AddScreenText(target,{x,y},text.c_str(),14,color);
        y+=14.f;
    }
}

void DrawNetworkErrors(const CAiBrain& brain) {
    int column=0;
    for (const auto& entry:brain.mSkirmish->mNetworks)
        DrawNetworkErrors(*entry.second,column++);
}

} // namespace Moho