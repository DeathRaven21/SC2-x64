#include "vendorbp.h"
#include "../vendorbp_fixture.h"

namespace vendorbp {
using namespace vendor32;
void Setup() {
    SetupTypes();
    for (U descriptor:descriptors) Describe(descriptor,0xb8);
}
std::string Apply(Environment& env,int kind) {
    static Spec rules[3];
    U data[0xb8/4]{};
    U obj=P(data),type=types[kind];
    Init(obj,type,rules[kind]);
    CheckObject(obj,type);
    if (kind!=1) {
        U copy[2]{};
        Check(Call(kind ? 0x623240 : 0x623110,{obj,0,0,0,P(copy)})==P(copy));
        Check(copy[0]==obj && copy[1]==type);
    }
    auto ok=env.Apply(obj,type);
    Call(Slot(obj,3),{0,obj});
    auto result=bpdata::U32(ok)+env.Snapshot(obj,type);
    Call(Slot(obj,2),{0,obj},{0});
    return result;
}
void Archive(int count) {
    for (U j=0;j<3;++j) {
        catalogtest::Driver driver(types[j],j==2 ? 0xb8 : 0xbc,Make,j==1 ? types[0] : types[j]);
        catalogtest::Run(driver,count,false,"vendorbp32.tmp");
    }
}
void Finish() {
    Check(!Word(Call(0x5488b0)+0x24));
    Shutdown();
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return vendorbp::Run(argc,argv);
}
