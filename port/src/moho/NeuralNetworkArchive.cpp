#include "NeuralNetworkArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "NeuralNetwork.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

// The pointer slots themselves receive archive IDs. The original does not
// transfer their targets, the learning rate or the rolling error vector.
template<class Archive> void Layer(Archive* a,void* p,int,RRef*) {           // 0x66c0c0, 0x66c2f0
    auto& layer=*static_cast<NeuralNetworkLayer*>(p);
    Value(*a,layer.mNodes);
    Value(*a,layer.mChildNodes);
    Value(*a,layer.mParentNodes);
    Value(*a,layer.mLinear);
    Value(*a,layer.mUseMomentum);
    Value(*a,layer.mMomentum);
    for (auto* slot:{&layer.mParent,&layer.mChild}) {
        auto ref=RPointerType<NeuralNetworkLayer>::MakeRef(slot);
        if constexpr (std::is_same_v<Archive,ReadArchive>) a->PreRegister(ref);
        else a->PreRegisterOwned(ref);
    }
    Field(*a,layer.mBiasWeights);
    Field(*a,layer.mBias);
    Field(*a,layer.mOutput);
    Field(*a,layer.mDesired);
    Field(*a,layer.mErrors);
    Field(*a,layer.mWeights);
    Field(*a,layer.mChanges);
}

template<class Archive> void Network(Archive* a,void* p,int version,RRef*) { // 0x66c550, 0x66c620
    auto& net=*static_cast<NeuralNetwork*>(p);
    Field(*a,net.mInput);
    Field(*a,net.mHidden);
    Field(*a,net.mOutput);
    if (version>1) {
        if constexpr (std::is_same_v<Archive,ReadArchive>) a->ReadUInt(&net.mTrainingCount);
        else a->WriteUInt(net.mTrainingCount);
    }
}
} // namespace

void NEURAL_RegisterArchive() {
    RTYPE_RegisterVector<float>(".?AV?$vector@MV?$allocator@M@std@@@std@@");
    RTYPE_RegisterVector<std::vector<float>>(                                // 0x66b1f0
        ".?AV?$vector@V?$vector@MV?$allocator@M@std@@@std@@"
        "V?$allocator@V?$vector@MV?$allocator@M@std@@@std@@@2@@std@@");
    static BlueprintType<NeuralNetworkLayer> layer("NeuralNetworkLayer",      // 0x667580
        ".?AVNeuralNetworkLayer@Moho@@",[](auto& t){t.mVersion=1;});
    static SerSaveLoadHelper<NeuralNetworkLayer> fields(Layer<ReadArchive>,Layer<WriteArchive>);
    static BlueprintType<NeuralNetwork> net("NeuralNetwork",                 // 0x6688e0
        ".?AVNeuralNetwork@Moho@@",[](auto& t){t.Defaults(); t.mVersion=2;});
    static SerSaveLoadHelper<NeuralNetwork> network(Network<ReadArchive>,Network<WriteArchive>);
    RPointerType<NeuralNetworkLayer>::Get();
}
} // namespace Moho