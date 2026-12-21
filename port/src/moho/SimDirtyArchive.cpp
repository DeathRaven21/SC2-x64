#include "SimDirtyArchive.h"
#include "ArchiveFields.h"
#include "Entity.h"
#include "Sim.h"

namespace Moho {
// The entity database owns the objects. The simulation only stores the
// update order and a null pointer to mark the end of the list.
void WriteDirtyEntities(gpg::WriteArchive& archive,const Sim& sim) {
    for (auto* n=sim.mDirty.mNext;n!=&sim.mDirty;n=n->mNext)
        archive_fields::TransferUnowned(archive,static_cast<Entity::DirtyLink*>(n)->entity);
    archive_fields::TransferUnowned(archive,static_cast<Entity*>(nullptr));
}

void ReadDirtyEntities(gpg::ReadArchive& archive,Sim& sim) {
    for (;;) {
        Entity* entity=nullptr;
        archive_fields::TransferUnowned(archive,entity);
        if (!entity) break;
        entity->mDirty.MoveToTailOf(&sim.mDirty);
    }
}
} // namespace Moho
