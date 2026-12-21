#include "blueprint_types.h"
#include "neuralser_native.h"

namespace neuralser {
using Ptr=RPointerType<NeuralNetworkLayer>;
struct Native {
    static void Register() {
        NEURAL_RegisterArchive();
        NEURAL_RegisterArchive();
        SER_RunHelpers();
        auto* layer=bptest::Describe<NeuralNetworkLayer>();
        bptest::Describe<NeuralNetwork>();
        auto* t=bptest::Describe<NeuralNetworkLayer::Matrix>();
        Require(bptest::Describe<NeuralNetworkLayer*>()->mUnk60);
        bptest::Constructors<NeuralNetwork>();
        NeuralNetwork n;
        bptest::CheckObject(&n.mInput,layer);
        Pointer(&n.mInput);
        Pointer<NeuralNetworkLayer>(nullptr);
        auto& m=n.mInput.mWeights;
        auto* idx=t->IsIndexed();
        idx->SetCount(&m,7);
        Require(idx->GetCount(&m)==7);
        auto r=idx->SubscriptIndex(&m,5);
        Require(r.mObj==&m[5] && r.mType==RTYPE_Of<neural::Row>());
        idx->SetCount(&m,3);
        bptest::Lexical(t,&m);
    }
    static void Finish() {}
    template<class Archive> static void Transfer(Archive& a,neural::Native& n,
                                                 std::unique_ptr<NeuralNetwork>& owned,const Sample& d) {
        constexpr bool read=std::is_same_v<Archive,BinaryReadArchive>;
        auto* type=RTYPE_Of<NeuralNetwork>();
        auto* layer=RTYPE_Of<NeuralNetworkLayer>();
        RRef owner{};
        archive_fields::Field(a,n.net.mInput.mOutput);
        Require(n.net.mInput.mOutput.size()==d.Inputs());
        archive_fields::Field(a,n.net.mInput.mWeights);
        Require(n.net.mInput.mWeights.size()==d.Inputs());
        if (d.Owned()) {
            if constexpr (read) archive_fields::TransferOwned(a,owned);
            else a.WritePointer(REF_MakeDynamic(&n.net),kTrackOwned,&owner);
        } else if (!d.Mode()) archive_fields::Field(a,n.net);
        else if (d.Mode()==1) {
            if constexpr (read) type->mSerLoad(&a,&n.net,d.Version(),nullptr);
            else type->mSerSave(&a,&n.net,d.Version(),nullptr);
        } else for (auto* l:{&n.net.mInput,&n.net.mHidden,&n.net.mOutput}) {
            if (d.Mode()==3) archive_fields::Field(a,*l);
            else if constexpr (read) layer->mSerLoad(&a,l,1,nullptr);
            else layer->mSerSave(&a,l,1,nullptr);
        }
        auto& model=owned?*owned:n.net;
        for (auto* l:{&model.mOutput,&model.mInput,&model.mHidden})
            for (auto* slot:{&l->mChild,&l->mParent}) {
                if constexpr (read) {
                    auto* next=a.ReadPointer(&owner);
                    Require(next->mObj==slot && next->mType==Ptr::Get());
                } else a.WritePointer(Ptr::MakeRef(slot),kTrackUnowned,&owner);
            }
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        neural::Native n;
        d.Prepare(n,true);
        n.net.mTrainingCount=d.Counter();
        std::unique_ptr<NeuralNetwork> owned;
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Transfer(a,n,owned,d);
        Require(!a.mResets);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        neural::Native n;
        if (!d.Fresh()) d.Prepare(n,false);
        std::unique_ptr<NeuralNetwork> owned;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Transfer(a,n,owned,d);
        Require(bool(owned)==d.Owned());
        auto& net=owned?*owned:n.net;
        Require(net.mTrainingCount==d.LoadedCounter());
        if (d.Fresh()) {
            Require(!net.mSim && net.mName.empty());
            Require(net.mHidden.mMeanErrors.empty() && net.mOutput.mMeanErrors.empty());
            DumpRestored(net);
            d.Train(net,true);
            DumpRestored(net);
        } else {
            Require(net.mSim==&n.sim && net.mName=="Test");
            neural::DumpNetwork(net);
            d.Train(net,true);
            neural::DumpNetwork(net);
        }
    }
};
} // namespace neuralser
int main(int argc,char** argv) {
    try { return simarmy::Cases<neuralser::Native>(argc>1 ? std::atoi(argv[1]):512,"neuralser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"neuralser %s\n",e.what()); return 2; }
}