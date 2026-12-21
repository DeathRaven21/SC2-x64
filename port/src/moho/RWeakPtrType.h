#pragma once
#include "Task.h"
#include "gpg/Archive.h"
#include "gpg/Str.h"
#include <type_traits>

namespace Moho {

// Original instances include STaskEventLinkage (0x4079c0), CTaskThread
// (0x40a1e0) and IUnit (0x5e4740). WeakPtr links are intrusive and do
// not take ownership. The indexed and pointer interfaces are identical.
template<class T> class RWeakPtrType final : public gpg::RType, public gpg::RIndexed {
    using Pointer=WeakPtr<T>;
    static gpg::RRef Target(T* object) {
        if constexpr (std::is_polymorphic_v<T>) return gpg::REF_MakeDynamic(object);
        else return gpg::REF_Make(object);
    }
public:
    explicit RWeakPtrType(const char* descriptor) {
        gpg::RTYPE_Register(&typeid(Pointer),this,descriptor);
    }
    const char* GetName() const override {
        static const auto name=gpg::STR_Printf("WeakPtr<%s>",gpg::RTYPE_Of<T>()->GetName());
        return name.c_str();
    }
    std::string GetLexical(const gpg::RRef& ref) const override {
        auto object=static_cast<const Pointer*>(ref.mObj)->Get();
        if (!object) return "NULL";
        return "["+gpg::RTYPE_Of<T>()->GetLexical(Target(object))+"]";
    }
    const gpg::RIndexed* IsIndexed() const override { return this; }
    const gpg::RIndexed* IsPointer() const override { return this; }
    void Init() override {
        mSize=sizeof(Pointer);
        mVersion=1;
        mSerLoad=&Load;
        mSerSave=&Save;
    }
    gpg::RRef SubscriptIndex(void* slot,int) const override {
        return Target(static_cast<Pointer*>(slot)->Get());
    }
    int GetCount(void* slot) const override {
        return static_cast<Pointer*>(slot)->Get() ? 1 : 0;
    }
    static T* ReadTarget(gpg::ReadArchive* archive,gpg::RRef* owner) {
        auto info=archive->ReadPointer(owner);
        if (!info->mObj) return nullptr;
        auto ref=gpg::REF_UpcastStatic({info->mObj,info->mType},gpg::RTYPE_Of<T>());
        return static_cast<T*>(ref.mObj);
    }
    static void Load(gpg::ReadArchive* archive,void* object,int,gpg::RRef* owner) {
        static_cast<Pointer*>(object)->Set(ReadTarget(archive,owner));
    }
    static void Save(gpg::WriteArchive* archive,void* object,int,gpg::RRef* owner) {
        WriteTarget(archive,static_cast<Pointer*>(object)->Get(),owner);
    }
    static void WriteTarget(gpg::WriteArchive* archive,T* target,gpg::RRef* owner) {
        archive->WritePointer(Target(target),gpg::kTrackUnowned,owner);
    }
};
} // namespace Moho
