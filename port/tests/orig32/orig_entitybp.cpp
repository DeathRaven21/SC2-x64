#include "../entitybp_fixture.h"

namespace entitybp {
using namespace entitytest;
static Spec spec;
void Setup(bool binary) {
    entitytest::Register();
    if (!binary) Describe(0x153659c,0x198);
}
void Finish() { entitytest::Shutdown(); }
std::string Test(Environment& env,bool exercise) {
    U data[0x198/4]{};
    U obj=P(data);
    reftest::Text id;
    id.assign("entity_default",14);
    Check(Call(0x55f190,{0,P(&id)},{obj,P(&spec)})==obj);
    Check(!(Call(Slot(obj,4),{0,obj})&255) && !Call(Slot(obj,5),{0,obj}));
    auto result=bpdata::U32(env.Apply(obj,type));
    trace.clear();
    auto post=[&]() {
        Call(Slot(obj,3),{0,obj});
        for (U i=0;i<4;++i) {
            auto p=Word(obj+0x178+8*i);
            trace+=p ? std::string(reinterpret_cast<stats32::Text*>(p+0x28)->c_str())+";" : "-;";
        }
    };
    post();
    result+=env.Snapshot(obj,type);
    if (exercise) {
        post();
        for (auto key:{"/preserve","other"}) {
            Call(0x405770,{0,obj+0x158},{P(key),U(std::strlen(key))});
            post();
        }
    }
    Call(Slot(obj,2),{0,obj},{0});
    return result+trace;
}

}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return entitybp::Run(argc,argv);
}
