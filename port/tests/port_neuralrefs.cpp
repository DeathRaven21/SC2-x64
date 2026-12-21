#include "neuralser_native.h"
#include "neuralrefs_fixture.h"

namespace neuralrefs {
using namespace gpg;
struct Native {
    NeuralNetwork network;
    static void Register() { NEURAL_RegisterArchive();SER_RunHelpers(); }
    static void Finish() {}
    void RowReference(Row& row,bool missing) {
        auto* object=missing ? nullptr:&row;
        auto ref=REF_MakeDynamic(object);
        Check(ref.mObj==object && ref.mType==RTYPE_Of<Row>());
        Print(U(ref.mObj!=nullptr));
        if (ref.mObj) DumpFloats(*static_cast<Row*>(ref.mObj));
    }
    void LayerReference(U k,bool empty,bool missing) {
        using Ptr=RPointerType<NeuralNetworkLayer>;
        NeuralNetworkLayer* layers[]{&network.mInput,&network.mHidden,&network.mOutput};
        auto* p=empty ? nullptr:layers[k];
        auto** slot=missing ? nullptr:&p;
        auto ref=Ptr::MakeRef(slot);
        Check(ref.mObj==slot && ref.mType==Ptr::Get());
        Print(U(ref.mObj!=nullptr));
        if (!ref.mObj) return;
        auto* layer=*Ptr::FromRef(ref);
        Print(U(layer==layers[0] ? 1:layer==layers[1] ? 2:layer==layers[2] ? 3:0));
    }
};
} // namespace neuralrefs
int main(int argc,char** argv) { return neuralrefs::Run<neuralrefs::Native>(argc,argv); }