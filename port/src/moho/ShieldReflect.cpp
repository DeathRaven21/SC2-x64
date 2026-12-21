#include "Shield.h"
#include "BlueprintType.h"
#include "MeshBlueprint.h"
#include "gpg/RFastVectorType.h"

namespace Moho {
namespace {
using namespace gpg;

// Each nested field starts a new, empty owner reference. Mesh pointers
// participate in the blueprint table and never transfer ownership.
void Load(ReadArchive* archive,void* object,int,RRef*) {                      // 0x8ac980
    auto& panel=*static_cast<PanelDef*>(object);
    RRef rotation{},mesh{};
    archive->Read(RTYPE_Of<Quaternionf>(),&panel.mRotation,&rotation);
    ReadMeshPointer(*archive,panel.mMesh,&mesh);
    archive->ReadUInt(&panel.mOrnament);
    archive->ReadUInt(&panel.mTick);
    archive->ReadBool(&panel.mActive);
}
void Save(WriteArchive* archive,void* object,int,RRef*) {                    // 0x8aca10
    auto& panel=*static_cast<PanelDef*>(object);
    RRef rotation{},mesh{};
    archive->Write(RTYPE_Of<Quaternionf>(),&panel.mRotation,&rotation);
    WriteMeshPointer(*archive,panel.mMesh,&mesh);
    archive->WriteUInt(panel.mOrnament);
    archive->WriteUInt(panel.mTick);
    archive->WriteBool(panel.mActive);
}
} // namespace

gpg::RType* Shield::GetClass() const { return gpg::RTYPE_Of<Shield>(); }    // 0x8a8120
gpg::RRef Shield::GetDerivedObjectRef() { return {this,GetClass()}; }         // 0x8a8140

void Shield::RegisterReflection() {
    Entity::RegisterReflection();
    MESH_RegisterReflection();
    static BlueprintType<Shield> shield("Shield",".?AVShield@Moho@@",
        [](BlueprintType<Shield>& type) {                                     // 0x8a8240
            type.Base<Entity>();
            type.mVersion=1;
        });
    static BlueprintType<PanelDef> panel("PanelDef",".?AUPanelDef@Moho@@",
        [](BlueprintType<PanelDef>& type) { type.Copyable(); });              // 0x8a8390
    static gpg::SerSaveLoadHelper<PanelDef> serializer(Load,Save);            // 0x8ab760
    gpg::RTYPE_RegisterFastVector<PanelDef>(".?AV?$fastvector@UPanelDef@Moho@@@gpg@@");
}
} // namespace Moho
