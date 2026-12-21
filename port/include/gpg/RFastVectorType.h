#pragma once
#include "gpg/Archive.h"
#include "gpg/Str.h"
#include "gpg/fastvector.h"
#include "gpg/managed_fastvector.h"

namespace gpg {

template<class T> struct RFastVectorDefault {
    static T Get() { return T{}; }
};

// Typed object arrays are registered by their capacity-independent base, independently
// of the inline capacity supplied by each owner. Reads retain existing storage.
template<class T> struct RFastVectorType final : RType,RIndexed {
    using Vector=std::conditional_t<std::is_trivially_copyable_v<T>,fastvector<T>,managed_fastvector<T>>;
    explicit RFastVectorType(const char* descriptor) {
        RTYPE_Register(&typeid(Vector),this,descriptor);
    }
    const char* GetName() const override {                                     // 0x609f80, 0x60a390
        static const auto name=STR_Printf("fastvector<%s>",RTYPE_Of<T>()->GetName());
        return name.c_str();
    }
    void Init() override {
        mSize=sizeof(Vector);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),GetCount(ref.mObj));
    }
    const RIndexed* IsIndexed() const override { return this; }
    RRef SubscriptIndex(void* p,int i) const override {
        return REF_MakeDynamic(&(*static_cast<Vector*>(p))[i]);
    }
    int GetCount(void* p) const override { return int(static_cast<Vector*>(p)->size()); }
    void SetCount(void* p,unsigned n) const override {                          // 0x60a0f0, 0x60a510
        static_cast<Vector*>(p)->resize(n,RFastVectorDefault<T>::Get());
    }
    static void Load(ReadArchive* a,void* p,int,RRef* owner) {                 // 0x60ac50, 0x60b010
        auto& v=*static_cast<Vector*>(p);
        unsigned n=0;
        a->ReadUInt(&n);
        v.resize(n,RFastVectorDefault<T>::Get());
        for (auto& item:v) a->Read(RTYPE_Of<T>(),&item,owner);
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {                // 0x60ad10, 0x60b100
        auto& v=*static_cast<Vector*>(p);
        a->WriteUInt(unsigned(v.size()));
        for (auto& item:v) a->Write(RTYPE_Of<T>(),&item,owner);
    }
};

template<class T> void RTYPE_RegisterFastVector(const char* descriptor) {
    static RFastVectorType<T> type(descriptor);
}

} // namespace gpg
