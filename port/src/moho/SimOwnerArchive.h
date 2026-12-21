#pragma once
#include "ArchiveFields.h"
#include <stdexcept>

namespace Moho {
class ISimResources;
class CSimResources;

// The session owns the pointer. Sim stores a borrowed view at +0x924,
// +0x9d0, +0x9d4 or +0x9cc. A database can resolve its sim back-pointer
// while reading its own fields, before the new owner is installed.
namespace sim_archive {
template<class T> void WriteOwned(gpg::WriteArchive& a,T* value) {
    gpg::RRef owner{};
    a.WritePointer(gpg::REF_MakeDynamic(value),gpg::kTrackOwned,&owner);
}

template<class T>
void ReadOwned(gpg::ReadArchive& a,T*& view,std::unique_ptr<T>& storage) {
    if (view!=storage.get()) throw std::logic_error("cannot replace borrowed simulation data");
    auto* previous=view;
    view=nullptr;
    try {
        archive_fields::TransferOwned(a,storage);
    } catch (...) {
        view=previous;
        throw;
    }
    view=storage.get();
}

void WriteResources(gpg::WriteArchive&,ISimResources*);                       // 0x88f990
void ReadResources(gpg::ReadArchive&,ISimResources*&,std::shared_ptr<CSimResources>&); // 0x88f810
} // namespace sim_archive
} // namespace Moho
