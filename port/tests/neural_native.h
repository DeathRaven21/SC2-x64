#pragma once
#include "neural_fixture.h"
#include "../src/moho/NeuralNetwork.h"
#include "../src/moho/Sim.h"

namespace neural {
using namespace Moho;
inline void DumpFloats(const Row& row) {
    Print(unsigned(row.size()));
    for (auto v:row) Print(v);
}
inline void DumpNetwork(const NeuralNetwork& net) {
    Print(net.mTrainingCount);
    for (auto* layer:{&net.mInput,&net.mHidden,&net.mOutput}) {
        Print(layer->mNodes); Print(layer->mChildNodes); Print(layer->mParentNodes);
        Print(layer->mLearningRate); Print(layer->mMomentum);
        Print(unsigned(layer->mLinear)+256u*layer->mUseMomentum);
        for (auto* matrix:{&layer->mWeights,&layer->mChanges}) {
            Print(unsigned(matrix->size()));
            for (auto& row:*matrix) DumpFloats(row);
        }
        for (auto* row:{&layer->mOutput,&layer->mDesired,&layer->mErrors,&layer->mMeanErrors,
                       &layer->mBiasWeights,&layer->mBias}) DumpFloats(*row);
        std::puts("");
    }
}

struct Native {
    Sim sim;
    CRandomStream random;
    NeuralNetwork net;
    void Init(U seed,U inputs,U hidden,U outputs) {
        random=CRandomStream(seed);
        sim.mRandom=&random;
        net.Init(sim,"Test",int(inputs),int(hidden),int(outputs));
        Check(net.mName=="Test" && net.mSim==&sim);
        Check(net.mInput.mChild==&net.mHidden && net.mOutput.mParent==&net.mHidden);
        Check(net.mHidden.mParent==&net.mInput && net.mHidden.mChild==&net.mOutput);
        Check(!net.mOutput.mChild && !net.mInput.mParent);
    }
    void Options(bool linear,bool plain) {
        for (auto* layer:{&net.mInput,&net.mHidden,&net.mOutput}) {
            layer->mLearningRate=layer->mMomentum=0;
            layer->mUseMomentum=false;
        }
        net.ResetLearningRate();
        net.SetLinear(linear);
        if (!plain) net.EnableMomentum();
    }
    void Weights(const Row& a,const Row& b,const Row& c,const Row& d) { net.SetWeights(a,b,c,d); }
    void Input(int i,float value) { net.SetInput(i,value); }
    void Target(int i,float value) { net.SetDesired(i,value); }
    void Forward() { net.FeedForward(); }
    void Back() {
        net.mInput.CalculateErrors();
        net.mOutput.AdjustWeights();
        net.BackPropagate();
    }
    void Train(const Row& a,const Row& b,int count) { net.Train(a,b,count); }
    void Sample() {
        for (int i=-1;i<=net.mOutput.mNodes;++i) Print(net.Output(i));
        Print(net.HighestOutput());
        Print(net.MeanSquaredError());
        DumpFloats(net.Outputs());
        std::puts("");
    }
    void Dump() {
        Print(random.mTwister.mIndex);
        DumpNetwork(net);
    }
    void Clear() { net.Clear(); }
};
} // namespace neural
