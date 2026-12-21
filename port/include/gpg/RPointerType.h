#pragma once
#include "Archive.h"
#include "RType.h"
#include <new>
#include <type_traits>

namespace gpg {

template<class T> inline constexpr const char* PointerDescriptor = nullptr;

// RPointerType<Moho::CLuaConOutputHandler> at 0x19354d0. The type describes
// the pointer slot, while indexing exposes the referenced object's type.
template<class T> class RPointerType : public RType, public RIndexed {
public:
    static RType* Get() {                              // 0x425120
        static RPointerType type;
        return RTYPE_Of<T*>();
    }
    const char* GetName() const override {             // 0x4251e0
        static const std::string name = std::string(RTYPE_Of<T>()->GetName()) + "*";
        return name.c_str();
    }
    void Init() override {                             // 0x425340
        mUnk60 = true;
        mSize = sizeof(T*);
        mFuncs[0] = reinterpret_cast<void*>(New);
        mFuncs[1] = reinterpret_cast<void*>(CopyNew);
        mFuncs[2] = reinterpret_cast<void*>(DeleteSlot);
        mFuncs[3] = reinterpret_cast<void*>(Construct);
        mFuncs[4] = reinterpret_cast<void*>(CopyConstruct);
    }
    std::string GetLexical(const RRef& ref) const override { // 0x425370
        T* target = *static_cast<T* const*>(ref.mObj);
        if (!target) return "NULL";
        return "[" + RTYPE_Of<T>()->GetLexical(ObjectRef(target)) + "]";
    }
    const RIndexed* IsIndexed() const override { return this; } // 0x4254f0
    const RIndexed* IsPointer() const override { return this; } // 0x425500
    int GetCount(void* slot) const override { return *static_cast<T**>(slot) ? 1 : 0; } // 0x425510
    RRef SubscriptIndex(void* slot, int index) const override { // 0x425520
        T* first = *static_cast<T**>(slot);
        return ObjectRef(first && index ? first + index : first);
    }
    void AssignPointer(void* slot, const TrackedPointerInfo* source) const override { // 0x425560
        RRef ref{source->mObj, source->mType};
        *static_cast<T**>(slot) = static_cast<T*>(REF_UpcastStatic(ref, RTYPE_Of<T>()).mObj);
    }

    static RRef MakeRef(T** slot) { return {slot, Get()}; } // 0x425070, 0x4258a0, 0x425b20
    static RRef ObjectRef(T* object) {                       // 0x425ae0, 0x426080
        if constexpr (std::is_polymorphic_v<T>) return REF_MakeDynamic(object);
        else return REF_Make(object);
    }
    static T** FromRef(const RRef& src) {                   // 0x4250a0
        return static_cast<T**>(REF_UpcastStatic(src, Get()).mObj);
    }

private:
    RPointerType() { RTYPE_Register(&typeid(T*), this, PointerDescriptor<T>); }    // 0x4252d0
    static void DeleteSlot(void* slot) { ::operator delete(slot); } // 0x425640

    // Default construction leaves the pointer value untouched.
    static RRef* New(RRef* out) {                            // 0x425670
        return Construct(out, ::operator new(sizeof(T*)));
    }
    static RRef* CopyNew(RRef* out, RRef* source) {          // 0x4256b0
        return CopyConstruct(out, ::operator new(sizeof(T*)), source);
    }
    static RRef* Construct(RRef* out, void* place) {         // 0x425740
        *out = MakeRef(static_cast<T**>(place));
        return out;
    }
    static RRef* CopyConstruct(RRef* out, void* place, RRef* source) { // 0x425770
        *out = MakeRef(place ? ::new (place) T*(*FromRef(*source)) : nullptr);
        return out;
    }
};

} // namespace gpg
