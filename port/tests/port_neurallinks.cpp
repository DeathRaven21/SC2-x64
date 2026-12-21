#include "blueprint_types.h"
#include "neuralser_native.h"
#include "neurallinks_fixture.h"
#include "../src/moho/NeuralNetworkLinks.h"

namespace neurallinks {
using namespace Moho;
using namespace gpg;
using Pointers=std::vector<NeuralNetwork*>;
struct Native {
    NeuralNetwork borrowed;
    static void Register() {
        NEURAL_RegisterLinks();
        SER_RunHelpers();
        bptest::Describe<NeuralNetwork*>();
        bptest::Describe<NeuralNetworkRefs>();
        bptest::Describe<Pointers>();
        NeuralNetwork net;
        neuralser::Pointer(&net);
        neuralser::Pointer<NeuralNetwork>(nullptr);
    }
    static void Finish() {}
    void Write(FILE* f,U i) {
        Sample d{i};
        neural::Native n;
        neuralser::Sample{i}.Prepare(n,true);
        NeuralNetwork* p[]{nullptr,&borrowed,&n.net};
        NeuralNetworkRefs names;
        Pointers data;
        auto* idx=RTYPE_Of<Pointers>()->IsIndexed();
        idx->SetCount(&data,d.Size()+2);
        idx->SetCount(&data,d.Size());
        for (U k=0;k<d.Size();++k) {
            auto ref=idx->SubscriptIndex(&data,k);
            Require(ref.mObj==&data[k] && ref.mType==RTYPE_Of<NeuralNetwork*>());
            data[k]=p[d.Pick(k)];
        }
        for (U k=d.Count();k;--k) names[d.Key(k-1)]=p[d.Pick(k)];
        bptest::Lexical(RTYPE_Of<NeuralNetworkRefs>(),&names);
        bptest::Lexical(RTYPE_Of<Pointers>(),&data);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&borrowed));
        archive_fields::Field(a,names);
        archive_fields::Field(a,data);
        // Repeated keys still consume all their values.
        a.WriteUInt(3);
        for (U k:{0,1,2}) {
            a.WriteString(d.Key(5));
            archive_fields::TransferUnowned(a,p[d.Pick(k)]);
        }
        for (U k:{0,1,2}) archive_fields::TransferUnowned(a,p[d.Pick(k)]);
        RRef owner{};
        a.WritePointer(REF_MakeDynamic(&n.net),kTrackOwned,&owner);
        Require(!a.mResets);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        NeuralNetworkRefs names{{"old",&borrowed}},dups;
        Pointers data(6);
        std::unique_ptr<NeuralNetwork> owned;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&borrowed));
            archive_fields::Field(a,names);
            archive_fields::Field(a,data);
            RRef owner{};
            RTYPE_Of<NeuralNetworkRefs>()->mSerLoad(&a,&dups,1,&owner);
            NeuralNetwork* temp[3]{};
            for (auto& q:temp) archive_fields::TransferUnowned(a,q);
            archive_fields::TransferOwned(a,owned);
            Require(owned && owned.get()!=&borrowed);
            NeuralNetwork* p[]{nullptr,&borrowed,owned.get()};
            Require(RTYPE_Of<Pointers>()->IsIndexed()->GetCount(&data)==int(d.Size()));
            for (U k=0;k<d.Size();++k) Require(data[k]==p[d.Pick(k)]);
            Require(names.size()==d.Count());
            for (U k=0;k<d.Count();++k) Require(names.at(d.Key(k))==p[d.Pick(k+1)]);
            Require(dups.size()==1 && dups.at(d.Key(5))==p[d.Pick(0)]);
            for (U k=0;k<3;++k) Require(temp[k]==p[d.Pick(k)]);
        }
        Require(owned->mTrainingCount==1);
    }
};
} // namespace neurallinks
int main(int argc,char** argv) {
    try { return simarmy::Cases<neurallinks::Native>(argc>1 ? std::atoi(argv[1]):512,"neurallinks64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"neurallinks %s\n",e.what()); return 2; }
}