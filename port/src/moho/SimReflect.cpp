#include "SimReflect.h"
#include "Sim.h"
#include "BlueprintType.h"

namespace Moho {
using namespace gpg;

void SIM_RegisterReflection() {                                               // 0x8737f0, 0x107fdd0
    static BlueprintType<Sim> type("Sim",".?AVSim@Moho@@",
        [](BlueprintType<Sim>& t) { t.mVersion=2; });                           // 0x873850
}

ReadArchive& ReadSim(ReadArchive& a,Sim*& sim,RRef* owner) {
    auto* p=a.ReadPointer(owner);
    sim=p->mObj ? static_cast<Sim*>(REF_UpcastStatic({p->mObj,p->mType},RTYPE_Of<Sim>()).mObj)
                : nullptr;
    return a;
}

WriteArchive& WriteSim(WriteArchive& a,Sim* sim,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(sim),kTrackUnowned,owner);                  // 0x63d110
    return a;
}
} // namespace Moho
