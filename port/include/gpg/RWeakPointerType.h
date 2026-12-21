#pragma once
#include "RType.h"
#include <memory>
#include <new>
#include <type_traits>

namespace gpg {

// Reflection for the original boost::weak_ptr<T>. The six lifecycle slots
// own a weak reference. The target stays live only while formatting it.
// Addresses below identify the INetNATTraversalProvider instantiation.
template<class T> class RWeakPointerType final : public RType {
    using Weak=std::weak_ptr<T>;
public:
    explicit RWeakPointerType(const char* descriptor) {                       // 0x4a8f30
        RTYPE_Register(&typeid(Weak),this,descriptor);
    }
    const char* GetName() const override {                                    // 0x4a87a0
        static const std::string name=std::string("boost::weak_ptr<")+RTYPE_Of<T>()->GetName()+">";
        return name.c_str();
    }
    void Init() override {                                                     // 0x4a8840
        mSize=sizeof(Weak);
        mFuncs[0]=reinterpret_cast<void*>(New);
        mFuncs[1]=reinterpret_cast<void*>(CopyNew);
        mFuncs[2]=reinterpret_cast<void*>(Delete);
        mFuncs[3]=reinterpret_cast<void*>(Construct);
        mFuncs[4]=reinterpret_cast<void*>(CopyConstruct);
        mFuncs[5]=reinterpret_cast<void*>(Destroy);
    }
    std::string GetLexical(const RRef& ref) const override {                   // 0x4a8880
        if (!ref.mObj) return "NULL";
        auto object=static_cast<const Weak*>(ref.mObj)->lock();                // 0x4a8af0
        if (!object) return "NULL";
        return "["+RTYPE_Of<T>()->GetLexical(ObjectRef(object.get()))+"]";
    }
    static RRef ObjectRef(T* object) {                                         // 0x4a8e50, 0x4a8ff0
        // A native host may implement the interface without registering
        // its concrete type. Keep the interface address in that case.
        if constexpr (std::is_polymorphic_v<T>) {
            if (object && RTYPE_Lookup(&typeid(*object))) return REF_MakeDynamic(object);
        }
        return REF_Make(object);
    }
    static RRef MakeRef(Weak* slot) { return REF_Make(slot); }                 // 0x4a8eb0, 0x4a91a0
    static Weak* FromRef(const RRef& ref) {                                    // 0x4a9340
        if (!ref.mType) return nullptr;
        return static_cast<Weak*>(REF_UpcastStatic(ref,RTYPE_Of<Weak>()).mObj);
    }
private:
    static const Weak& Source(const RRef& ref) {
        auto* source=FromRef(ref);
        if (!source) throw BadRefCast(nullptr,"invalid weak pointer reference");
        return *source;
    }
    static RRef* New(RRef* out) {                                              // 0x4a8bb0
        *out=MakeRef(new Weak);
        return out;
    }
    static RRef* CopyNew(RRef* out,RRef* source) {                             // 0x4a8c00
        *out=MakeRef(new Weak(Source(*source)));
        return out;
    }
    static void Delete(void* slot) { delete static_cast<Weak*>(slot); }         // 0x4a8ca0
    static RRef* Construct(RRef* out,void* slot) {                             // 0x4a8cd0
        *out=MakeRef(slot ? ::new (slot) Weak : nullptr);
        return out;
    }
    static RRef* CopyConstruct(RRef* out,void* slot,RRef* source) {             // 0x4a8d20
        *out=MakeRef(slot ? ::new (slot) Weak(Source(*source)) : nullptr);
        return out;
    }
    static void Destroy(void* slot) { static_cast<Weak*>(slot)->~Weak(); }      // 0x4a8da0
};

} // namespace gpg
