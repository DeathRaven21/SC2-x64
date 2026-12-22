// gpg reflection core: literal 64-bit port of exe 0xb5c170 .. 0xb5cc70 (type registry and RType).
// Class names RObject / RType / RRef come from the exe's RTTI; member names are descriptive.
// Each comment gives the original address and how the 32-bit function took its arguments.
//
// Registrations for original game types supply their x86 RTTI names to
// preserve initialization order across toolchains. Native-only registrations
// without original names follow those entries in type_info::before order.
#pragma once
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>

namespace gpg {

class RType;
class ReadArchive;
class WriteArchive;
struct SerSaveConstructResult;
struct SerConstructResult;
struct TrackedPointerInfo;

// {object, type}: 8 bytes in the original.
struct RRef {
    void* mObj = nullptr;
    RType* mType = nullptr;
    // 0xb5ec50. Dispatch the delete slot for a non-null object. This
    // reference remains unchanged, and is no longer safe to dereference.
    void Delete() const;
};

// The RIndexed subobject has its own four-slot vtable (0x133a760).
// Pointers implement the same interface with a count of zero or one.
struct RIndexed {
    virtual RRef SubscriptIndex(void* object, int index) const = 0;
    virtual int GetCount(void* object) const = 0;
    virtual void SetCount(void*, unsigned) const {}                             // 0x402870
    virtual void AssignPointer(void*, const TrackedPointerInfo*) const {}       // 0x402860
};

// One field of a type, and also one base-class entry (the original uses the same 0x14-byte struct for both; for a
// base entry the name is unused).
struct RField {
    const char* mName = nullptr;   // +0
    RType* mType = nullptr;        // +4
    int mOffset = 0;               // +8
    int mV = 0;                    // +0xc
    const char* mDesc = nullptr;   // +0x10
};

class RObject {                    // vtable 0x131f4a4
public:
    virtual RType* GetClass() const = 0;        // slot 0
    virtual RRef GetDerivedObjectRef() = 0;     // slot 1
    virtual ~RObject() {}                       // slot 2
    // 0xb5cc50 (ecx = this, eax = type): GetClass()->IsDerivedFrom(type, null).
    bool IsA(const RType* type) const;
};

class RType : public RObject {     // vtable 0x13a5f90, 0x64 bytes in the original
public:
    RType();                                             // 0xb5cb00 (ecx = this)
    ~RType() override;                                   // slot 2: 0xb5cb80
    RType* GetClass() const override;                    // slot 0: 0x402840 (cached lookup of typeid(RType))
    RRef GetDerivedObjectRef() override;                 // slot 1: 0x4027e0 {this, GetClass()}
    virtual const char* GetName() const = 0;             // slot 3
    virtual std::string GetLexical(const RRef& ref) const;                 // slot 4: 0xb5c850 "<name> at 0x<ptr>"
    virtual bool SetLexical(const RRef& ref, const char* text) const;      // slot 5: 0xb5c890 false
    virtual const RIndexed* IsIndexed() const;               // slot 6: 0x4027b0 null
    virtual const RIndexed* IsPointer() const;               // slot 7: 0x4027d0 null
    virtual const void* IsEnumType() const;              // slot 8: 0x4027c0 null
    virtual void Init();                                 // slot 9: 0xb5c690 empty
    virtual void Finish();                               // slot 10: 0xb5c6e0 sorts the fields by name

    // 0xb5c720 (stack = this, esi = &base): records the base and copies its fields with the base offset added.
    void AddBase(const RField& base);
    // 0xb5c7c0 (eax = this, stack = name): binary search; the fields must be sorted (Finish).
    const RField* GetFieldNamed(const char* name) const;
    // 0xb5cc70 (ecx = this, stack = base, offset or null): true when base is this type or one of its ancestors.
    // *offset receives the offset of the base inside this type. The loop over the bases does not stop at the first
    // hit when offset is given: a later base that also derives from it resets *offset on the way (original behaviour).
    bool IsDerivedFrom(const RType* base, int* offset) const;
    // 0xb5cbe0 (esi = this): enters the type in the by-name map and appends it to the type list.
    void RegisterName();
    // 0xb5cd20 (ecx = this, esi = result): calls the type's first function pointer (+0x48), which makes a new
    // object of the type and returns a reference to it.
    RRef NewRef() const { RRef tmp; return *reinterpret_cast<RRef* (*)(RRef*)>(mFuncs[0])(&tmp); }

    bool mInitStarted = false;     // +4
    bool mInitFinished = false;    // +5
    int mSize = 0;                 // +8
    int mVersion = 0;              // +0xc (0xb5c680 sets it to 3)
    // Serializer functions, installed by the type's serializer helper (see gpg/Archive.h):
    void (*mSerSaveConstructArgs)(WriteArchive*, void* object, int version, RRef* owner, SerSaveConstructResult* result) = nullptr;   // +0x10
    void (*mSerSave)(WriteArchive*, void* object, int version, RRef* owner) = nullptr;                                                 // +0x14
    void (*mSerLoadConstruct)(ReadArchive*, int version, RRef* owner, SerConstructResult* result) = nullptr;                           // +0x18
    void (*mSerLoad)(ReadArchive*, void* object, int version, RRef* owner) = nullptr;                                                  // +0x1c
    int mUnk20[2] = {};            // +0x20, +0x24
    std::vector<RField> mBases;    // +0x28
    std::vector<RField> mFields;   // +0x38
    void* mFuncs[6] = {};          // +0x48 .. +0x5c: per-type function pointers (new / copy / delete ..., set by Init)
    bool mUnk60 = false;           // +0x60
};

inline void RRef::Delete() const {
    if (mObj) reinterpret_cast<void (*)(void*)>(mType->mFuncs[2])(mObj);
}

inline bool RObject::IsA(const RType* type) const { return GetClass()->IsDerivedFrom(type, nullptr); }

// Enumeration type (exe RTTI name REnumType): an RType plus a list of named values. 0x78 bytes in the original.
struct REnumValue { int mValue; const char* mName; };
class REnumType : public RType {
public:
    const void* IsEnumType() const override { return this; }  // 0x41f190, vtable 0x133b604 slot 8
    // slot 4: 0xb5ce00. The name of the value; a value without a name is printed by the type of int.
    std::string GetLexical(const RRef& ref) const override;
    // slot 5: 0xb5ceb0. "A|B|0x10": names (case ignored, optional prefix) or numbers, or-ed together. Nothing is
    // stored when any part fails.
    bool SetLexical(const RRef& ref, const char* text) const override;
    // 0xb5cd40 (eax = text, stack = this): the text after the prefix, when it starts with it (case sensitive).
    const char* StripPrefix(const char* text) const;
    // 0xb5cd90 (stack = this, eax = name, ecx = value)
    void AddEnum(const char* name, int value);
    // 0xb5cdc0 (edi = this, stack = name, out): case ignored, first match.
    bool GetEnumValue(const char* name, int* out) const;

    const char* mPrefix = nullptr;          // +0x64
    std::vector<REnumValue> mEnums;         // +0x68
};

// 0xb632e0 (ecx = text, stack = end, out): [-] decimal, 0x hexadecimal or 0 octal number that runs to end or to the
// terminator. Quirks kept from the original: of the capital letters only 'A' is accepted, and it counts as -22;
// lower-case letters are not checked against being hexadecimal digits beyond "less than the base".
bool STR_ParseNumber(const char* text, const char* end, int* out);

// 0xb5c470 (stack = type_info, type): enters a type in the registry; an existing entry is kept.
void RTYPE_Register(const std::type_info* info, RType* type);
// The optional original name is copied, including the leading dot from
// the x86 type descriptor. Lookup still uses this process's std::type_info.
void RTYPE_Register(const std::type_info* info, RType* type, const char* originalName);
// 0xb5c4a0 (stack = type_info): the registered type or null. The first lookup of a type runs its Init and
// RegisterName.
RType* RTYPE_Lookup(const std::type_info* info);
// 0xb5c500: initialises every registered type that has not been looked up yet.
void RTYPE_InitAll();
// 0xb5c9c0 (stack = name): the initialised type with that name, or null.
RType* RTYPE_FindNamed(const char* name);
// 0xb5ca00: number of entries in the by-name map.  0xb5ca10 (stack = index): entry of the type list.
int RTYPE_NamedCount();
RType* RTYPE_At(int index);
// 0xb5c960: the type list itself (types in the order they were initialised).
const std::vector<RType*>& RTYPE_GetList();
// The cached lookup the original repeats inline at every use (one static pointer per type and call site group).
template <class T> RType* RTYPE_Of() {
    static RType* sType = nullptr;
    if (!sType) sType = RTYPE_Lookup(&typeid(T));
    return sType;
}
// 0x63a240 for a type without virtual functions: {object, type of T}.
template <class T> RRef REF_Make(T* object) {
    RRef r;
    r.mObj = object;
    r.mType = RTYPE_Of<T>();
    return r;
}
// The per-thread cache of the last dynamic types seen, one per instantiation of REF_MakeDynamic (three entries of
// {type_info, type} in the original's thread-local block). 0x40a540 steps 4-7: the search looks at entries 0 and 2
// only (it steps by two), a miss is looked up in the registry, and the result moves to the front.
struct RTypeCacheEntry { const std::type_info* mInfo = nullptr; RType* mType = nullptr; };
RType* RTYPE_CachedLookup(RTypeCacheEntry* cache, const std::type_info* info);
// 0x40a540 (stack = result, object) for a type with virtual functions: {start of the complete object, its dynamic
// type}. When the dynamic type does not derive from T in the registry the object pointer is left as it is.
template <class T> RRef REF_MakeDynamic(T* object) {
    RRef r;
    RType* stat = RTYPE_Of<T>();
    if (!object || typeid(*object) == typeid(T)) {
        r.mObj = object;
        r.mType = stat;
        return r;
    }
    static thread_local RTypeCacheEntry sCache[3];
    RType* dyn = RTYPE_CachedLookup(sCache, &typeid(*object));
    // A native UI host can supply a concrete implementation of an abstract
    // engine class without its own reflection record. Only the declared
    // base is known in that case. Derived Lua casts must still fail.
    if (!dyn) return {object, stat};
    int offset = 0;
    bool derived = dyn->IsDerivedFrom(stat, &offset);
    r.mType = dyn;
    r.mObj = derived ? static_cast<void*>(reinterpret_cast<char*>(object) - offset) : static_cast<void*>(object);
    return r;
}
// 0xb5ca20 (stack = result, &source, target): the reference seen as the target type, walking the bases
// (depth first); {null, null} when the type does not derive from it; {null, target} when the object is null.
RRef REF_UpcastStatic(const RRef& source, const RType* target);

// Thrown when a reference is used as a type it does not have (exe RTTI name BadRefCast, vtable 0x13a5fc0;
// a std::runtime_error). Neither constructor has a direct caller in the exe; they are reached through inlined
// cast helpers.
class BadRefCast : public std::runtime_error {
public:
    // 0xb5c230 (ecx = prefix, stack = this, text): prefix + text; a null prefix is "type error: ".
    BadRefCast(const char* prefix, const char* text);
    // 0xb5c310 (ecx = prefix, stack = this, from, to): prefix + from + " to " + to; a null prefix is
    // "type error: can't convert ".
    BadRefCast(const char* prefix, const char* from, const char* to);
};

} // namespace gpg
