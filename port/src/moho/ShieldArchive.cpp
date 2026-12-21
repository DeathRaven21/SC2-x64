#include "ShieldArchive.h"
#include "Shield.h"
#include "AniManipulatorFields.h"
#include "EntityArchive.h"
#include "SimReflect.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;

void SaveArgs(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* result) { // 0x8a9480
    RRef owner{};
    WriteSim(*a,static_cast<Shield*>(p)->mSim,&owner);
    result->mState=kTrackUnowned;
}
void Construct(ReadArchive* a,int,RRef*,SerConstructResult* result) {          // 0x8a9630
    Sim* sim=nullptr;
    RRef owner{};
    ReadSim(*a,sim,&owner);
    if (!sim) throw std::runtime_error("Shield archive requires a simulation");
    result->SetUnowned(REF_MakeDynamic(new Shield(*sim,Shield::ArchiveTag{})),0);
}

// 0x8acab0, 0x8acc80. The simulation archives its shield list separately.
// An archive shell has no new live ID and does not join that list here.
template<class Archive> void Fields(Archive* a,void* p,int version,RRef*) {
    using namespace ani_fields;
    constexpr bool read=std::is_same_v<Archive,ReadArchive>;
    auto& shield=*static_cast<Shield*>(p);
    Field<Entity>(*a,shield);
    Field(*a,shield.mSeen);
    Field<WeakPtr<Entity>>(*a,shield.mOwner);
    Value(*a,shield.mReflectChance);
    Value(*a,shield.mDamageAbsorb);
    if constexpr (read) a->ReadUInt(&shield.mReactivateTick);
    else a->WriteUInt(shield.mReactivateTick);
    Field(*a,shield.mShape);
    Field(*a,shield.mSize);
    if constexpr (read) a->ReadString(&shield.mOwnerTexture);
    else a->WriteString(shield.mOwnerTexture);
    Value(*a,shield.mActive);
    Value(*a,shield.mHasPanels);
    Field<fastvector<PanelDef>>(*a,shield.mPanels);
    if (version>0) Value(*a,shield.mRestoreOldHealth);
}
} // namespace

void SHIELD_RegisterArchive() {
    ENTITY_RegisterArchive();
    ENTITYSET_RegisterReflection();
    Shield::RegisterReflection();
    static SerSaveConstructHelper<Shield> save(SaveArgs);
    static SerConstructHelper<Shield> create(Construct,[](void* p){ delete static_cast<Shield*>(p); });
    static SerSaveLoadHelper<Shield> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
