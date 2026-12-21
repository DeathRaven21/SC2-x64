#include "costumebp.h"
#include "../costumebp_fixture.h"

namespace costumebp {
using namespace costume32;
void Setup() {
    SetupTypes();
    Describe(0x1536958,0x54);
    Describe(0x153698c,0x9c);
    Describe(0x15369b8,0x4c);
    Describe(0x15369ec,0x70);
    Describe(0x1536a20,0x10);
    Describe(0x1536aa0,0x10);
}
std::string Apply(Environment& env,bool set) {
    static Spec spec[2];
    U data[0x9c/4]{};
    U obj=P(data),type=types[set];
    Init(obj,type,spec[set]);
    CheckObject(obj,type);
    U copy[2]{};
    Check(Call(set ? 0x5641c0 : 0x5640b0,{obj,0,0,0,P(copy)})==P(copy));
    Check(copy[0]==obj && copy[1]==type);
    auto ok=env.Apply(obj,type);
    Call(Slot(obj,3),{0,obj});
    auto result=bpdata::U32(ok)+env.Snapshot(obj,type);
    if (!set) for (auto key:keys) {
        reftest::Text text;
        text.assign(key,std::strlen(key));
        result+=char(Call(0x561750,{0,0,0,0,0,P(&text)},{obj}));
    }
    Call(Slot(obj,2),{0,obj},{0});
    return result;
}
void Archive(int n) {
    for (U j=0;j<2;++j) {
        catalogtest::Driver driver(types[j],0xb0+4*j,Make);
        catalogtest::Run(driver,n,false,"costumebp32.tmp");
    }
}
void Finish() {
    Check(!Word(Call(0x5488b0)+0x24));
    ShutdownTypes();
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return costumebp::Run(argc,argv);
}
