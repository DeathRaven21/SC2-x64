#include "OccupancyArchive.h"
#include "BlueprintType.h"
#include "BuildOccupancy.h"
#include "gpg/Archive.h"

namespace Moho {
namespace {
// COGrid is supplied by the map owner. Its reflected field binds that same
// object to a pointer index. The terrain masks and transient spatial index
// are rebuilt by their owners and have no bytes in this field.
void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {                        // 0x83ea00
    a->PreRegister(gpg::REF_MakeDynamic(static_cast<BuildOccupancy*>(p)));
}
void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {                       // 0x83ea40
    a->PreRegisterOwned(gpg::REF_MakeDynamic(static_cast<BuildOccupancy*>(p)));
}
} // namespace

void OCCUPANCY_RegisterArchive() {
    static BlueprintType<BuildOccupancy> type("COGrid",".?AVCOGrid@Moho@@",nullptr);
    static gpg::SerSaveLoadHelper<BuildOccupancy> fields(Load,Save);
}
} // namespace Moho
