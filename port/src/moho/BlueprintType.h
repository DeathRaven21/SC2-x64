#pragma once
#include "gpg/RType.h"
#include <cstddef>
#include <new>

namespace Moho {

// Shared registration steps used by blueprint records. Call Defaults only
// for records which install all four default lifetime operations in Init.
template<class T> class BlueprintType final : public gpg::RType {
    const char* name;
    void (*define)(BlueprintType&);
    static gpg::RRef* New(gpg::RRef* out) {
        *out=gpg::REF_MakeDynamic(new T);
        return out;
    }
    static const T& Source(gpg::RRef* ref) {
        auto value=gpg::REF_UpcastStatic(*ref,gpg::RTYPE_Of<T>());
        return *static_cast<const T*>(value.mObj);
    }
    static gpg::RRef* Copy(gpg::RRef* out,gpg::RRef* source) {
        *out=gpg::REF_MakeDynamic(new T(Source(source)));
        return out;
    }
    static gpg::RRef* ConstructCopy(gpg::RRef* out,void* place,gpg::RRef* source) {
        *out=gpg::REF_MakeDynamic(place ? new (place) T(Source(source)) : nullptr);
        return out;
    }
    static void Delete(void* p) { delete static_cast<T*>(p); }
    static gpg::RRef* Construct(gpg::RRef* out,void* place) {
        *out=gpg::REF_MakeDynamic(place ? new (place) T : nullptr);
        return out;
    }
    static void Destroy(void* p) { static_cast<T*>(p)->~T(); }
public:
    BlueprintType(const char* n,const char* descriptor,void (*builder)(BlueprintType&))
        : name(n),define(builder) {
        gpg::RTYPE_Register(&typeid(T),this,descriptor);
    }
    const char* GetName() const override { return name; }
    void Init() override {
        mSize=sizeof(T);
        if (define) define(*this);
        Finish();
    }
    void Defaults() {
        mFuncs[0]=reinterpret_cast<void*>(&New);
        mFuncs[2]=reinterpret_cast<void*>(&Delete);
        mFuncs[3]=reinterpret_cast<void*>(&Construct);
        mFuncs[5]=reinterpret_cast<void*>(&Destroy);
    }
    // Only types with all six callbacks support both copy forms.
    void Copyable() {
        Defaults();
        mFuncs[1]=reinterpret_cast<void*>(&Copy);
        mFuncs[4]=reinterpret_cast<void*>(&ConstructCopy);
    }
    template<class B> void Base() {
        auto* base=gpg::RTYPE_Of<B>();
        AddBase({base->GetName(),base,0});
    }
    template<class M> void Field(const char* label,std::size_t offset,const char* doc=nullptr,int flags=3) {
        mFields.push_back({label,gpg::RTYPE_Of<M>(),int(offset),flags,doc});
    }
};
} // namespace Moho
