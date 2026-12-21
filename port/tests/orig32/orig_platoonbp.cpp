#include "platoon_bp.h"
#include "../platoonbp_fixture.h"

namespace platoonbp {
using namespace platoon32;
static Spec spec;
void Setup(bool binary) {
    Prepare();
    if (binary) return;
    Check(Call(0x575a40)==platoon && Call(0x5761a0)==platoon);
    Describe(0x15374bc,0x5c);
    Describe(0x1537508,0x10);
    Describe(0x15374dc,0x70);
}
std::string Apply(Environment& env) {
    Object p{};
    p.Init(spec);
    auto obj=P(&p);
    CheckObject(obj,platoon);
    U typed[2]{};
    Check(Call(0x577290,{obj,0,0,0,P(typed)})==P(typed) && typed[0]==obj && typed[1]==platoon);
    bool ok=env.Apply(obj,platoon);
    Call(Slot(obj,3),{0,obj});
    auto output=bpdata::U32(ok)+env.Snapshot(obj,platoon);
    Call(Slot(obj,2),{0,obj},{0});
    return output;
}
void Archive(int n) {
    catalogtest::Driver driver(platoon,0x80,Create);
    catalogtest::Run(driver,n,false,"platoon32.tmp");
}
void Finish() {
    ReleaseType(platoon);
    ReleaseType(squad);
    Shutdown();
}
} // namespace platoonbp

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return platoonbp::Run(argc,argv);
}
