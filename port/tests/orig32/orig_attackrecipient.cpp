#include "attacker_types.h"
#include "../attackrecipient_fixture.h"

namespace attackrecipient {
using bvser32::Word;
struct Entry {
    U vt=0x1368d9c,prev=P(&prev),next=P(&prev);
};
static U listener;
struct Original {
    Entry output[slots],input[slots];
    static void Init() {
        scripttask32::Setup();
        attacker32::RegisterTypes();
        Call(0xb661b0);
        listener=bvser32::Lookup(0x1545f38);
    }
    static void Finish() {
        attacker32::ReleaseTypes();
        scripttask32::Finish();
    }
    void Save(FILE* f,U i) {
        bvser32::Writer a(f);
        for (auto& e:output) cmdlist32::Bind(a,false,P(&e),listener);
        U owner[2]{};
        for (U j=0;j<=i%35;++j) {
            U ptr=P(Pick(output,i,j));
            Check(Call(0x69d570,{P(owner),ptr},{P(&a)})==P(&a));
        }
    }
    void Load(FILE* f,U i) {
        bvser32::Reader a(f);
        for (auto& e:input) cmdlist32::Bind(a,true,P(&e),listener);
        U owner[2]{},out=~0u;
        for (U j=0;j<=i%35;++j) {
            Check(Call(0x69d510,{P(owner),0,0,0,P(&a),P(&out)})==P(&a));
            Check(out==P(Pick(input,i,j)));
        }
        for (auto& e:input) Check(e.prev==P(&e.prev) && e.next==P(&e.prev));
    }
};
} // namespace attackrecipient

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdactionser::Cases<attackrecipient::Original>(argc,argv,"attackrecipient32.tmp");
}
