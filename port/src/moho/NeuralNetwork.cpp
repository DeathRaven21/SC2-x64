#include "NeuralNetwork.h"
#include "Sim.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace Moho {
namespace {
// The x86 loops accumulate the even and odd products separately, then
// add the final unpaired product. Reassociating changes later training.
template<class Product>
float Sum(int count,Product product) {
    float even=0,odd=0,last=0;
    int i=0;
    for (;i+1<count;i+=2) {
        even=product(i)+even;
        odd=product(i+1)+odd;
    }
    if (i<count) last=product(i);
    return (odd+even)+last;
}

// Clear retains the shape and neighbor links for reinitialization.
void RequireNodes(const NeuralNetworkLayer& layer) {
    if (layer.mOutput.size()!=std::size_t(layer.mNodes))
        throw std::logic_error("neural layer has been cleared");
}

float Sigmoid(float v) {
    // 0x66753d. Preserve the x87 range reduction, including very small
    // nonzero outputs for large negative inputs, until the final store.
    float result;
    __asm__ volatile(
        "fld1\n\tflds %1\n\tfchs\n\tfldl2e\n\tfmulp\n\t"
        "fld %%st(0)\n\tfrndint\n\tfxch %%st(1)\n\t"
        "fsub %%st(1),%%st(0)\n\tf2xm1\n\tfld1\n\tfaddp\n\t"
        "fscale\n\tfstp %%st(1)\n\tfadd %%st(1),%%st(0)\n\t"
        "fdivr %%st(1),%%st(0)\n\tfstps %0\n\tfstp %%st(0)"
        : "=m"(result) : "m"(v) : "st","st(1)","st(2)","st(3)");
    return result;
}
} // namespace

void NeuralNetworkLayer::Clear() {
    mWeights.clear();
    mChanges.clear();
    mBias.clear();
    mBiasWeights.clear();
    mOutput.clear();
    mDesired.clear();
    mErrors.clear();
    mMeanErrors.clear();
}

void NeuralNetworkLayer::Init(int count,NeuralNetworkLayer* parent,NeuralNetworkLayer* child) {
    if (count<0) throw std::invalid_argument("negative neural layer size");
    Clear();
    mNodes=count;
    mParent=parent;
    mChild=child;
    mParentNodes=parent ? parent->mNodes:0;
    mChildNodes=child ? child->mNodes:0;
    mOutput.resize(count);
    mDesired.resize(count);
    mErrors.resize(count);
    mMeanErrors.resize(count);
    if (child) {
        std::vector<float> row(mChildNodes);
        mWeights.assign(count,row);
        mChanges.assign(count,row);
        mBias.assign(mChildNodes,-1.f);
        mBiasWeights.resize(mChildNodes);
    }
}

void NeuralNetworkLayer::Randomize(CMersenneTwister& random) {
    auto weight=[&] { return float(random.Next()*0x1p-31-1.0); };
    for (auto& row:mWeights) for (float& v:row) v=weight();
    for (float& v:mBiasWeights) v=weight();
}

void NeuralNetworkLayer::CalculateErrors() {
    RequireNodes(*this);
    if (mChild) RequireNodes(*mChild);
    if (!mChild) {
        // Fresh archive loads omit the rolling error buffer. Preserve any
        // retained samples and supply zero history for missing nodes.
        if (mMeanErrors.size()<mOutput.size()) mMeanErrors.resize(mOutput.size());
        for (int i=0;i<mNodes;++i) {
            float v=mOutput[i];
            float error=((mDesired[i]-v)*(1.f-v))*v;
            mErrors[i]=error;
            if (error!=0.f) mMeanErrors[i]=(error+mMeanErrors[i])*.5f;
        }
    } else if (!mParent) {
        std::fill(mErrors.begin(),mErrors.end(),0.f);
    } else {
        for (int i=0;i<mNodes;++i) {
            float error=Sum(mChildNodes,[&](int j){ return mWeights[i][j]*mChild->mErrors[j]; });
            mErrors[i]=(error*(1.f-mOutput[i]))*mOutput[i];
        }
    }
}

void NeuralNetworkLayer::SetWeights(const std::vector<float>& flat) {
    if (flat.size()<std::size_t(mNodes)*mChildNodes)
        throw std::invalid_argument("missing neural network weights");
    std::size_t k=0;
    for (auto& row:mWeights) for (auto& w:row) w=gpg::LoadX87(flat[k++]);
}

void NeuralNetworkLayer::SetBiasWeights(const std::vector<float>& values) {
    if (values.size()<mBiasWeights.size()) throw std::invalid_argument("missing neural bias weights");
    for (std::size_t i=0;i<mBiasWeights.size();++i) mBiasWeights[i]=gpg::LoadX87(values[i]);
}

void NeuralNetworkLayer::AdjustWeights() {
    RequireNodes(*this);
    if (!mChild) return;
    RequireNodes(*mChild);
    for (int i=0;i<mNodes;++i) {
        for (int j=0;j<mChildNodes;++j) {
            float step=(mChild->mErrors[j]*mOutput[i])*mLearningRate;
            auto& weight=mWeights[i][j];
            auto& change=mChanges[i][j];
            if (mUseMomentum) weight=change*mMomentum+weight;
            weight+=step;
            change=step;
        }
    }
    for (int j=0;j<mChildNodes;++j)
        mBiasWeights[j]+=(mChild->mErrors[j]*mBias[j])*mLearningRate;
}

void NeuralNetworkLayer::CalculateOutputs() {
    RequireNodes(*this);
    if (!mParent) return;
    RequireNodes(*mParent);
    for (int i=0;i<mNodes;++i) {
        float total=Sum(mParentNodes,[&](int j) {
            return mParent->mWeights[j][i]*mParent->mOutput[j];
        });
        float value=mParent->mBias[i]*mParent->mBiasWeights[i]+total;
        mOutput[i]=!mChild && mLinear ? value:Sigmoid(value);
    }
}

void NeuralNetwork::Init(Sim& sim,std::string name,int inputs,int hidden,int outputs) {
    if (!sim.mRandom || inputs<0 || hidden<0 || outputs<0)
        throw std::invalid_argument("invalid neural network initialization");
    mSim=&sim;
    mName=std::move(name);
    mHidden.mNodes=hidden;
    mOutput.mNodes=outputs;
    mInput.Init(inputs,nullptr,&mHidden);
    mInput.Randomize(sim.mRandom->mTwister);
    mHidden.Init(hidden,&mInput,&mOutput);
    mHidden.Randomize(sim.mRandom->mTwister);
    mOutput.Init(outputs,&mHidden,nullptr);
    ResetLearningRate();
    EnableMomentum();
}

void NeuralNetwork::Clear() {
    mInput.Clear();
    mHidden.Clear();
    mOutput.Clear();
}

void NeuralNetwork::SetInput(int index,float value) {
    if (std::size_t(index)<mInput.mOutput.size()) mInput.mOutput[index]=value;
}

float NeuralNetwork::Output(int index) const {
    return std::size_t(index)<mOutput.mOutput.size() ? mOutput.mOutput[index]:0x1p31f;
}

void NeuralNetwork::SetDesired(int index,float value) {
    if (std::size_t(index)<mOutput.mDesired.size()) mOutput.mDesired[index]=value;
}

void NeuralNetwork::FeedForward() {
    mInput.CalculateOutputs();
    mHidden.CalculateOutputs();
    mOutput.CalculateOutputs();
}

void NeuralNetwork::BackPropagate() {
    mOutput.CalculateErrors();
    mHidden.CalculateErrors();
    mHidden.AdjustWeights();
    mInput.AdjustWeights();
}

void NeuralNetwork::Train(const std::vector<float>& inputs,const std::vector<float>& desired,
                          int iterations) {
    for (std::size_t i=0;i<inputs.size() && i<mInput.mOutput.size();++i)
        mInput.mOutput[i]=gpg::LoadX87(inputs[i]);
    FeedForward();
    for (std::size_t i=0;i<desired.size() && i<mOutput.mDesired.size();++i)
        mOutput.mDesired[i]=gpg::LoadX87(desired[i]);
    // Activations stay fixed throughout the requested updates.
    for (int i=0;i<iterations;++i) BackPropagate();
    ++mTrainingCount;
}

int NeuralNetwork::HighestOutput() const {
    auto& values=mOutput.mOutput;
    if (values.empty()) throw std::logic_error("empty neural network output");
    return int(std::max_element(values.begin(),values.end())-values.begin());
}

float NeuralNetwork::MeanSquaredError() const {
    RequireNodes(mOutput);
    float sum=0;
    for (int i=0;i<mOutput.mNodes;++i) {
        float d=mOutput.mOutput[i]-mOutput.mDesired[i];
        sum=d*d+sum;
    }
    return sum/float(mOutput.mNodes);
}

void NeuralNetwork::ResetLearningRate() {
    mInput.mLearningRate=mHidden.mLearningRate=mOutput.mLearningRate=.2f;
}

void NeuralNetwork::SetLinear(bool linear) {
    mInput.mLinear=mHidden.mLinear=mOutput.mLinear=linear;
}

void NeuralNetwork::EnableMomentum() {
    for (auto* layer:{&mInput,&mHidden,&mOutput}) {
        layer->mUseMomentum=true;
        layer->mMomentum=.9f;
    }
}

void NeuralNetwork::SetWeights(const std::vector<float>& input,const std::vector<float>& inputBias,
                               const std::vector<float>& hidden,const std::vector<float>& hiddenBias) {
    mInput.SetWeights(input);
    mInput.SetBiasWeights(inputBias);
    mHidden.SetWeights(hidden);
    mHidden.SetBiasWeights(hiddenBias);
}
} // namespace Moho
