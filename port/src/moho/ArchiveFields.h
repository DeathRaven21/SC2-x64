#pragma once
#include "AniManipulatorFields.h"
#include <memory>
#include <type_traits>

namespace Moho::archive_fields {
using ani_fields::Field;
using ani_fields::Value;
using gpg::ReadArchive;
using gpg::WriteArchive;

// The reader may replace an existing pointer. Preserve the old allocation
// when a tracked reference resolves to exactly that object.
template<class T> void TransferOwned(ReadArchive& a,std::unique_ptr<T>& dst) {
    gpg::RRef owner{};
    auto* info=a.ReadPointer(&owner);
    T* next=nullptr;
    if (info->mObj) {
        next=static_cast<T*>(gpg::REF_UpcastStatic({info->mObj,info->mType},gpg::RTYPE_Of<T>()).mObj);
        info->mState=gpg::kTrackOwned;
    }
    if (next!=dst.get()) dst.reset(next);
}
template<class T> void TransferOwned(WriteArchive& a,const std::unique_ptr<T>& src) {
    gpg::RRef owner{};
    a.WritePointer(gpg::REF_MakeDynamic(src.get()),gpg::kTrackOwned,&owner);
}

template<class Enum,class Archive> void EnumField(Archive& a,int& slot) {
    auto value=static_cast<Enum>(slot);
    Field(a,value);
    if constexpr (std::is_same_v<Archive,ReadArchive>) slot=int(value);
}

template<class T> void TransferUnowned(ReadArchive& a,T*& dst) {
    gpg::RRef owner{};
    auto* info=a.ReadPointer(&owner);
    dst=info->mObj ? static_cast<T*>(gpg::REF_UpcastStatic({info->mObj,info->mType},gpg::RTYPE_Of<T>()).mObj)
                   : nullptr;
}
template<class T> void TransferUnowned(WriteArchive& a,T* src) {
    gpg::RRef owner{};
    a.WritePointer(gpg::REF_MakeDynamic(src),gpg::kTrackUnowned,&owner);
}
} // namespace Moho::archive_fields
