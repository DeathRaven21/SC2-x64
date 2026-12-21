#include "PlatoonArchive.h"
#include "ArchiveFields.h"
#include "Platoon.h"
#include "SimReflect.h"
#include "UnitWeapon.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {              // 0x840bd0
    out->SetUnowned(REF_MakeDynamic(new CSquad),0);
}

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {           // 0x84a9e0, 0x84aab0
    auto& squad=*static_cast<CSquad*>(p);
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    RRef sim{};
    if constexpr (reading) ReadSim(*a,squad.mSim,&sim);
    else WriteSim(*a,squad.mSim,&sim);
    Field(*a,static_cast<UnitSet&>(squad));
    Field(*a,squad.mClass);
    if constexpr (reading) a->ReadString(&squad.mFormationName);
    else a->WriteString(squad.mFormationName);
    Field(*a,squad.mTargetPriorities);
}
} // namespace

void SQUAD_RegisterArchive() {
    CPlatoon::RegisterReflection();
    SIM_RegisterReflection();
    AI_LUA_RegisterEnums();
    ENTITYSET_RegisterReflection();
    WEAPONPRIORITY_RegisterReflection();
    static SerConstructHelper<CSquad> create(Construct,[](void* p){delete static_cast<CSquad*>(p);});
    static SerSaveLoadHelper<CSquad> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}

// Each pointer transfers ownership. There is no count in this sequence.
// A null unowned reference terminates it even when there are no squads.
void WriteSquads(WriteArchive& a,const CPlatoon& platoon) {                   // 0x8492c0
    for (auto* squad:platoon.mSquads) {
        if (!squad) throw std::logic_error("null squad before archive terminator");
        RRef owner{};
        a.WritePointer(REF_MakeDynamic(squad),kTrackOwned,&owner);
    }
    TransferUnowned<CSquad>(a,nullptr);
}

void ReadSquads(ReadArchive& a,CPlatoon& platoon) {                           // 0x8491d0
    auto& squads=platoon.mSquads;
    for (;;) {
        RRef owner{};
        auto* info=a.ReadPointer(&owner);
        if (!info->mObj) return;
        auto* squad=static_cast<CSquad*>(REF_UpcastStatic(
            {info->mObj,info->mType},RTYPE_Of<CSquad>()).mObj);
        if (!squad || info->mState!=kTrackUnowned)
            throw std::runtime_error("invalid squad owner in platoon archive");
        squads.InsertRange(squads.end(),&squad,&squad+1);
        info->mState=kTrackOwned;
    }
}
} // namespace Moho
