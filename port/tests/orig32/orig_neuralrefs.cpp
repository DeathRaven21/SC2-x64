#include "neural_archive.h"
#include "../neuralrefs_fixture.h"

namespace neuralrefs {
using namespace net32;
struct Original {
    Network network;
    static void Register() { net32::Register(); }
    static void Finish() { net32::Finish(); }
    void RowReference(const Row& row,bool missing) {
        Vector data(row);
        U object=missing ? 0:P(&data),out[2]{~0u,~0u};
        Check(Call(0x66ac30,{object,0,0,0,P(out)})==P(out));
        Check(out[0]==object && out[1]==Lookup(0x153a134));
        neural::Print(U(out[0]!=0));
        if (out[0]) DumpFloats(out[0]);
        Call(0x66c050,{0,0,0,0,P(&data)});
    }
    void LayerReference(U k,bool empty,bool missing) {
        U layer=empty ? 0:network.p+0x28+k*0xa4,slot=missing ? 0:P(&layer);
        U out[2]{~0u,~0u};
        Check(Call(0x66cc20,{slot,0,0,0,P(out)})==P(out));
        Check(out[0]==slot && out[1]==layerPtr);
        neural::Print(U(out[0]!=0));
        if (!out[0]) return;
        auto p=Word(out[0]);
        neural::Print(U(p ? (p-network.p-0x28)/0xa4+1:0));
    }
};
} // namespace neuralrefs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return neuralrefs::Run<neuralrefs::Original>(argc,argv);
}