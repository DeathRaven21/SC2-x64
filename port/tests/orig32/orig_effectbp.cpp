#include "effectbp.h"
#include "../effectbp_fixture.h"

namespace effectbp {
using namespace fx32;
void Setup(bool binary) {
    fx32::Register();
    if (binary) return;
    Describe(0x1536450,0x28);
    Describe(0x1536498,0x330);
    Describe(0x1536474,0x80);
    Describe(0x15364c0,0x84);
    for (U t:types) Constructors(t);
    U storage[10]{};
    for (int phase=0;phase<2;++phase) {
        Call(0x55bb20,{P(storage)});
        Call(Slot(P(storage),6),{0,P(storage)});
        if (phase) Call(0x55bbd0,{0,0,0,0,P(storage)});
        else Call(Slot(P(storage),2),{0,P(storage)},{0});
        Check(storage[0]==0x131f4a4);
    }
    U empty[4]{};
    Call(0x55df10,{P(empty)});
}
std::string Apply(Environment& env,int which,bool reset) {
    U t=types[which],obj=Make(t);
    CheckObject(obj,t);
    const unsigned tags[]{5,3,4};
    for (auto method:{3u,4u,5u}) Check(Call(Slot(obj,method),{0,obj})==(tags[which]==method ? obj : 0));
    bool ok=env.Apply(obj,t);
    auto result=bpdata::U32(ok)+env.Snapshot(obj,t);
    if (reset) {
        Call(Slot(obj,6),{0,obj});
        result+=env.Snapshot(obj,t);
    }
    Drop(t,obj);
    return result;
}
void Finish() {
    for (U t:types) ReleaseType(t);
    ReleaseType(base);
    Shutdown();
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return effectbp::Run(argc,argv);
}
