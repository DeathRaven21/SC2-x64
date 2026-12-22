#pragma once
#include "RType.h"
#include <memory>

namespace gpg {

// A scoped slot owns one object. The indexed interface can inspect the
// pointee but cannot resize the slot or transfer ownership to it.
template<class T> class RScopedPointerType final : public RType,public RIndexed {
    using Owner=std::unique_ptr<T>;
public:
    explicit RScopedPointerType(const char* descriptor) {
        RTYPE_Register(&typeid(Owner),this,descriptor);
    }
    const char* GetName() const override {                                     // 0x880c30
        static const std::string name=std::string("boost::scoped_ptr<")+RTYPE_Of<T>()->GetName()+">";
        return name.c_str();
    }
    void Init() override { mSize=sizeof(Owner); }                              // 0x880cd0
    std::string GetLexical(const RRef& ref) const override {                    // 0x880ce0
        auto* owner=static_cast<const Owner*>(ref.mObj);
        if (!owner || !*owner) return "NULL";
        return "["+RTYPE_Of<T>()->GetLexical(REF_MakeDynamic(owner->get()))+"]";
    }
    const RIndexed* IsIndexed() const override { return this; }                 // 0x880e60
    const RIndexed* IsPointer() const override { return this; }                 // 0x880e70
    int GetCount(void* p) const override {                                     // 0x880e80
        return *static_cast<Owner*>(p) ? 1:0;
    }
    RRef SubscriptIndex(void* p,int) const override {                          // 0x880e90
        return REF_MakeDynamic(static_cast<Owner*>(p)->get());
    }
};

template<class T> void RTYPE_RegisterScopedPointer(const char* descriptor) {
    static RScopedPointerType<T> type(descriptor);
}
} // namespace gpg
