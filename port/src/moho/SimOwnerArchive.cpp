#include "SimOwnerArchive.h"
#include "SimResources.h"
#include "gpg/RSharedPointerType.h"

namespace Moho::sim_archive {

void WriteResources(gpg::WriteArchive& a,ISimResources* value) {
    gpg::RRef owner{};
    a.WritePointer(gpg::REF_MakeDynamic(value),gpg::kTrackShared,&owner);      // 0x8903a0
}

void ReadResources(gpg::ReadArchive& a,ISimResources*& view,std::shared_ptr<CSimResources>& storage) {
    if (view!=storage.get()) throw std::logic_error("cannot replace borrowed simulation resources");
    gpg::RRef owner{};
    gpg::SER_ReadShared(a,storage,&owner);
    view=storage.get();
}
} // namespace Moho::sim_archive
