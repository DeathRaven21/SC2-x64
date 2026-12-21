#include "SimArmyReflect.h"
#include "SimArmy.h"
#include "BlueprintType.h"

namespace Moho {
using namespace gpg;
namespace {

// The original abstract SimArmy archives only its IArmy base at +8.
// Derive the offset from a live instance for the native ABI.
void Describe(BlueprintType<SimArmy>& type) {                                   // 0x80b400
    struct Sample final : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } sample;
    auto* base=RTYPE_Of<IArmy>();
    auto offset=std::uintptr_t(static_cast<IArmy*>(&sample))-std::uintptr_t(&sample);
    type.AddBase({base->GetName(),base,int(offset)});                          // 0x817700
}

void Load(ReadArchive* a,void* object,int,RRef*) {                            // 0x80b590, 0x817760
    RRef owner{};
    a->Read(RTYPE_Of<IArmy>(),static_cast<IArmy*>(static_cast<SimArmy*>(object)),&owner);
}

void Save(WriteArchive* a,void* object,int,RRef*) {                           // 0x80b5a0, 0x8177b0
    RRef owner{};
    a->Write(RTYPE_Of<IArmy>(),static_cast<IArmy*>(static_cast<SimArmy*>(object)),&owner);
}
} // namespace

void ARMY_RegisterSim() {
    ARMY_RegisterReflection();
    static BlueprintType<SimArmy> type("SimArmy",".?AVSimArmy@Moho@@",Describe);
    static SerSaveLoadHelper<SimArmy> helper(Load,Save);
}

ReadArchive& ReadSimArmy(ReadArchive& a,SimArmy*& army,RRef* owner) {
    auto* p=a.ReadPointer(owner);
    army=p->mObj ? static_cast<SimArmy*>(REF_UpcastStatic({p->mObj,p->mType},RTYPE_Of<SimArmy>()).mObj)
                 : nullptr;
    return a;
}

WriteArchive& WriteSimArmy(WriteArchive& a,SimArmy* army,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(army),kTrackUnowned,owner);
    return a;
}
} // namespace Moho
