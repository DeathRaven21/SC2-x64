#pragma once
#include "gpg/RType.h"
#include <iosfwd>
#include <string>
#include <vector>

namespace Moho {
class CMersenneTwister;
class Sim;

class NeuralNetworkLayer : public gpg::RObject {
public:
    using Matrix=std::vector<std::vector<float>>;
    NeuralNetworkLayer()=default;                                             // 0x6669a0
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<NeuralNetworkLayer>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void Init(int count,NeuralNetworkLayer* parent,NeuralNetworkLayer* child);  // 0x666a50
    void Clear();                                                             // 0x666e50
    void Randomize(CMersenneTwister&);                                         // 0x666fd0
    void CalculateErrors();                                                   // 0x6670f0
    void SetWeights(const std::vector<float>&);                                // 0x6672b0
    void SetBiasWeights(const std::vector<float>&);                            // 0x667310
    void AdjustWeights();                                                     // 0x667350
    void CalculateOutputs();                                                  // 0x667440

    int mNodes=0,mChildNodes=0,mParentNodes=0;                                // +0x04..0x0c
    Matrix mWeights,mChanges;                                                  // +0x10,+0x20
    std::vector<float> mOutput,mDesired,mErrors,mMeanErrors;                   // +0x30..0x60
    std::vector<float> mBiasWeights,mBias;                                     // +0x70,+0x80
    float mLearningRate=0;                                                     // +0x90
    bool mLinear=false,mUseMomentum=false;                                     // +0x94,+0x95
    float mMomentum=.9f;                                                       // +0x98
    NeuralNetworkLayer* mParent=nullptr;
    NeuralNetworkLayer* mChild=nullptr;
};

class NeuralNetwork : public gpg::RObject {
public:
    NeuralNetwork()=default;                                                  // 0x6678b0
    NeuralNetwork(const NeuralNetwork&)=delete;
    NeuralNetwork& operator=(const NeuralNetwork&)=delete;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<NeuralNetwork>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void Init(Sim&,std::string name,int inputs,int hidden,int outputs);        // 0x667770
    void Clear();                                                             // 0x667ad0
    void SetInput(int index,float value);                                      // 0x667b00
    std::vector<float> Outputs() const { return mOutput.mOutput; }             // 0x667b20
    float Output(int index) const;                                             // 0x667be0
    void SetDesired(int index,float value);                                    // 0x667c10
    void FeedForward();                                                        // 0x667c30
    void BackPropagate();                                                      // 0x667c60
    void Train(const std::vector<float>& inputs,const std::vector<float>& desired,
               int iterations);                                               // 0x667c90
    int HighestOutput() const;                                                 // 0x667da0
    float MeanSquaredError() const;                                            // 0x667e40
    void ResetLearningRate();                                                  // 0x667ec0
    void SetLinear(bool);                                                      // 0x667ef0
    void EnableMomentum();                                                     // 0x667f10
    void SetWeights(const std::vector<float>& input,const std::vector<float>& inputBias,
                    const std::vector<float>& hidden,const std::vector<float>& hiddenBias); // 0x667f50

    void Dump(std::ostream&) const;                                             // 0x668190
    void LoadWeights();                                                       // 0x6683a0

    Sim* mSim=nullptr;                                                         // +0x04
    std::string mName;                                                         // +0x08
    unsigned mTrainingCount=0;                                                 // +0x24
    NeuralNetworkLayer mInput,mHidden,mOutput;                                 // +0x28,+0xcc,+0x170
};
} // namespace Moho
