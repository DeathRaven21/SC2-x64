#pragma once
#include "Archive.h"
#include <memory>
#include <type_traits>

namespace gpg {

// 0x5f7cf0 for AnimControl. Both indexed interfaces expose one pointee
// regardless of the requested index. Neither interface assigns ownership.
template<class T> class RSharedPointerType final : public RType,public RIndexed {
    using Shared=std::shared_ptr<T>;
public:
    explicit RSharedPointerType(const char* originalName) {
        RTYPE_Register(&typeid(Shared),this,originalName);
    }
    const char* GetName() const override {                                     // 0x5f1f60
        static const std::string name=std::string("boost::shared_ptr<")+RTYPE_Of<T>()->GetName()+">";
        return name.c_str();
    }
    void Init() override { mSize=sizeof(Shared); }                             // 0x5f2000
    std::string GetLexical(const RRef& ref) const override {                    // 0x5f2010
        auto* slot=static_cast<const Shared*>(ref.mObj);
        if (!slot || !*slot) return "NULL";
        return "["+RTYPE_Of<T>()->GetLexical(ObjectRef(slot->get()))+"]";
    }
    const RIndexed* IsIndexed() const override { return this; }                 // 0x5f2190
    const RIndexed* IsPointer() const override { return this; }                 // 0x5f21a0
    int GetCount(void* p) const override { return *static_cast<Shared*>(p) ? 1 : 0; }
    RRef SubscriptIndex(void* p,int) const override {                           // 0x5f21c0
        return ObjectRef(static_cast<Shared*>(p)->get());
    }
    static RRef ObjectRef(T* p) {
        if constexpr (std::is_polymorphic_v<T>) return REF_MakeDynamic(p);
        else return REF_Make(p);
    }
};

template<class T> void RTYPE_RegisterSharedPointer(const char* originalName) {
    static RSharedPointerType<T> type(originalName);
}

// The explicit serializer for shared ownership differs from the empty
// AssignPointer slot above. Legacy objects first seen as unowned transfer
// their reflected delete function to one shared control block.
template<class T> void SER_ReadShared(ReadArchive& in,std::shared_ptr<T>& out,RRef* owner=nullptr) {
    auto* info=in.ReadPointer(owner);                                          // 0x5fcd20
    if (!info->mObj) {
        out.reset();
        return;
    }
    if (info->mState==kTrackUnowned) {
        auto destroy=reinterpret_cast<void (*)(void*)>(info->mType->mFuncs[2]);
        if (!destroy) throw BadRefCast(nullptr,"shared object lacks a deleter");
        info->mState=kTrackShared;
        info->mShared=std::shared_ptr<T>(static_cast<T*>(info->mObj),destroy);
    }
    out=std::static_pointer_cast<T>(info->mShared);
}

template<class T> void SER_WriteShared(WriteArchive& out,const std::shared_ptr<T>& object,
                                      RRef* owner=nullptr) {                   // 0x5fcea0
    out.WritePointer(RSharedPointerType<T>::ObjectRef(object.get()),kTrackShared,owner);
}
} // namespace gpg
