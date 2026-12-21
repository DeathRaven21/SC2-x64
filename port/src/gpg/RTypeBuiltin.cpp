// gpg reflection: the built-in types (void, the integer types, bool, float, std::string, RType, RObject).
// Literal 64-bit port of exe 0xb5cff0 .. 0xb5ee90 with the conversions at 0xb5f460 .. 0xb5fdc0, the per-type
// function sets at 0xb622d0 .. and the integer parsers at 0xb63400 .. 0xb638c0.
// The original has one copy of every function per type; here the integer types share templates.
//
// Known differences:
//  - mSize is sizeof() in this build: equal to the original for the scalar types, larger for std::string (0x1c in
//    the original), RType (0x64) and RObject (4).
//  - The fixed formatter has room for every binary32 value, including
//    large magnitudes that overrun the original 30-character buffer.
#include "FloatText.h"
#include "gpg/Decimal.h"
#include "gpg/RType.h"
#include "gpg/MemBuffer.h"
#include "gpg/Archive.h"
#include "gpg/Rect.h"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <type_traits>

namespace gpg {

int gRTypeBuiltinAnchor = 0;        // referenced by RType.cpp so that this file is always linked

namespace {

// 0xb63400 (char), 0xb634b0 (short), 0xb63570 (long), 0xb63620 (signed char), 0xb636c0 (unsigned char),
// 0xb63770 (unsigned short), 0xb63810 (unsigned int), 0xb638c0 (unsigned long): STR_ParseNumber without an end
// pointer, with the running value cut to the width of the type at every step. (int uses STR_ParseNumber itself.)
template <class T> bool ParseInt(const char* text, T* out) {
    typedef typename std::make_unsigned<T>::type U;
    bool negative = false;
    if (*text == '-') { negative = true; text++; }
    U value = 0;
    int base = 10;
    if (*text == '0') {
        if (text[1] == 'x') { base = 16; text += 2; }
        else base = 8;
    }
    char c = *text;
    do {
        int digit;
        if (static_cast<unsigned char>(c - '0') <= 9) digit = c - '0';
        else if (static_cast<unsigned char>(c - 'a') <= 25 || c == 'A') digit = c - 0x57;
        else return false;
        if (digit >= base) return false;
        value = static_cast<U>(static_cast<unsigned>(base) * static_cast<unsigned>(value) + static_cast<unsigned>(digit));
        c = *++text;
    } while (c != 0);
    if (negative) value = static_cast<U>(0u - static_cast<unsigned>(value));
    *out = static_cast<T>(value);
    return true;
}

// The six per-type functions an integer type installs (int: 0xb625e0, 0xb62620, 0xb626b0, 0xb626c0, 0xb626f0,
// 0xb62750). A source reference is converted with REF_UpcastStatic (0x50b990) and used without a null check.
template <class T> T* FromRef(RRef* src) { return static_cast<T*>(REF_UpcastStatic(*src, RTYPE_Of<T>()).mObj); }
template <class T> RRef* FnNew(RRef* out) { *out = REF_Make(new T); return out; }
template <class T> RRef* FnCopyNew(RRef* out, RRef* src) { T* p = new T; *p = *FromRef<T>(src); *out = REF_Make(p); return out; }
template <class T> void FnDelete(void* p) { delete static_cast<T*>(p); }
template <class T> RRef* FnConstruct(RRef* out, void* place) { *out = REF_Make(static_cast<T*>(place)); return out; }
template <class T> RRef* FnCopyConstruct(RRef* out, void* place, RRef* src) {
    T* p = static_cast<T*>(place);
    if (p) *p = *FromRef<T>(src);
    *out = REF_Make(p);
    return out;
}
template <class T> void FnDestroy(void*) {}

// The compiler also emitted the base constructors for these same static
// instances at 0xb5d220, d440, d660, d880, daa0, dcc0, dee0, e100, e320,
// e600, e8e0 and eb40. The derived constructor installs the final vtable
// and registers the type. The base constructor alone does not register it.
// RIntType<T> (int: GetLexical 0xb5f6a0, SetLexical 0xb5f680, Init 0xb5f760)
template <class T> class RIntType : public RType {
public:
    std::string GetLexical(const RRef& ref) const override {
        char buf[32];
        int n = snprintf(buf, sizeof buf, "%d", static_cast<int>(*static_cast<const T*>(ref.mObj)));
        return std::string(buf, static_cast<size_t>(n));
    }
    bool SetLexical(const RRef& ref, const char* text) const override { return Parse(text, static_cast<T*>(ref.mObj)); }
    void Init() override { SetFuncs(); }

protected:
    static bool Parse(const char* text, int* out) { return STR_ParseNumber(text, nullptr, out); }
    template <class U> static bool Parse(const char* text, U* out) { return ParseInt<U>(text, out); }
    void SetFuncs() {
        mFuncs[0] = reinterpret_cast<void*>(&FnNew<T>);
        mFuncs[1] = reinterpret_cast<void*>(&FnCopyNew<T>);
        mFuncs[2] = reinterpret_cast<void*>(&FnDelete<T>);
        mFuncs[3] = reinterpret_cast<void*>(&FnConstruct<T>);
        mFuncs[4] = reinterpret_cast<void*>(&FnCopyConstruct<T>);
        mFuncs[5] = reinterpret_cast<void*>(&FnDestroy<T>);
    }
};

// intTypeInfo and its siblings (int: static init 0xb5d550, Init 0xb5d5b0, GetName 0xb5d5f0)
template <class T> class IntTypeInfo : public RIntType<T> {
public:
    IntTypeInfo(const char* name, const char* originalName) : mName(name) {
        RTYPE_Register(&typeid(T), this, originalName);
    }
    const char* GetName() const override { return mName; }
    void Init() override { this->mSize = static_cast<int>(sizeof(T)); RIntType<T>::Init(); this->Finish(); }
    const char* mName;
};

class VoidTypeInfo : public RType {                 // static init 0xb5cff0, Init 0xb5d050, GetName 0xb5d060
public:
    VoidTypeInfo() { RTYPE_Register(&typeid(void), this, ".X"); }
    const char* GetName() const override { return "void"; }
    void Init() override { mSize = 0; Finish(); }
};

class RBoolType : public RType {
public:
    std::string GetLexical(const RRef& ref) const override {                      // 0xb5e4d0
        // read as a byte: any non-zero byte is "true", as in the original
        return *static_cast<const unsigned char*>(ref.mObj) != 0 ? std::string("true", 4) : std::string("false", 5);
    }
    bool SetLexical(const RRef& ref, const char* text) const override {           // 0xb5e430
        bool* out = static_cast<bool*>(ref.mObj);
        if (_stricmp(text, "0") == 0 || _stricmp(text, "false") == 0 || _stricmp(text, "no") == 0) { *out = false; return true; }
        if (_stricmp(text, "1") == 0 || _stricmp(text, "true") == 0 || _stricmp(text, "yes") == 0) { *out = true; return true; }
        return false;
    }
};
class BoolTypeInfo : public RBoolType {             // static init 0xb5e520, Init 0xb5e580, GetName 0xb5e590
public:
    BoolTypeInfo() { RTYPE_Register(&typeid(bool), this, "._N"); }
    const char* GetName() const override { return "bool"; }
    void Init() override { mSize = 1; Finish(); }
};

class RFloatType : public RType {
public:
    std::string GetLexical(const RRef& ref) const override {                      // 0xb5e730
        return FloatText(*static_cast<const float*>(ref.mObj), FloatFormat::Fixed6).data;
    }
    bool SetLexical(const RRef& ref, const char* text) const override {           // 0xb5e710
        *static_cast<float*>(ref.mObj) = static_cast<float>(STR_Atof(text));
        return true;
    }
};
class FloatTypeInfo : public RFloatType {           // static init 0xb5e800, Init 0xb5e860, GetName 0xb5e870
public:
    FloatTypeInfo() { RTYPE_Register(&typeid(float), this, ".M"); }
    const char* GetName() const override { return "float"; }
    void Init() override { mSize = 4; Finish(); }
};

class RStringType : public RType {
public:
    std::string GetLexical(const RRef& ref) const override { return *static_cast<const std::string*>(ref.mObj); }   // 0xb5ea20
    bool SetLexical(const RRef& ref, const char* text) const override {                                            // 0xb5e9f0
        static_cast<std::string*>(ref.mObj)->assign(text, strlen(text));
        return true;
    }
};
class StringTypeInfo : public RStringType {         // static init 0xb5ea60, Init 0xb5eac0, GetName 0xb5ead0
public:
    StringTypeInfo() { RTYPE_Register(&typeid(std::string), this, ".?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"); }
    const char* GetName() const override { return "string"; }      // 0x133bb0c
    void Init() override { mSize = static_cast<int>(sizeof(std::string)); Finish(); }
};

class RObjectTypeInfo : public RType {              // static init 0xb5edb0, Init 0xb5ee10, GetName 0xb5ee20
public:
    RObjectTypeInfo() { RTYPE_Register(&typeid(RObject), this, ".?AVRObject@gpg@@"); }
    const char* GetName() const override { return "RObject"; }
    void Init() override { mSize = static_cast<int>(sizeof(RObject)); Finish(); }
};

class RTypeTypeInfo : public RType {                // static init 0xb5ec70, Init 0xb5ecd0, GetName 0xb5ecf0
public:
    RTypeTypeInfo() { RTYPE_Register(&typeid(RType), this, ".?AVRType@gpg@@"); }
    const char* GetName() const override { return "RType"; }
    void Init() override {
        mSize = static_cast<int>(sizeof(RType));
        // 0xb633a0: RObject is the one base, at offset 0.
        RType* base = RTYPE_Of<RObject>();
        RField entry;
        entry.mName = base->GetName();
        entry.mType = base;
        AddBase(entry);
        Finish();
    }
};

// 0xb5ad30..0xb5af40. Only the native object size and name are installed.
template<class T> class BufferTypeInfo final : public RType {
public:
    BufferTypeInfo() { RTYPE_Register(&typeid(MemBuffer<T>), this, std::is_const_v<T> ? ".?AU?$MemBuffer@$$CBD@gpg@@" : ".?AU?$MemBuffer@D@gpg@@"); }
    const char* GetName() const override {
        return std::is_const_v<T> ? "gpg::MemBuffer<char const>" : "gpg::MemBuffer<char>";
    }
    void Init() override { mSize = sizeof(MemBuffer<T>); Finish(); }
};
BufferTypeInfo<char> sBuffer;
BufferTypeInfo<const char> sConstBuffer;

// The original objects, in address order of their static initialisers.
VoidTypeInfo sVoid;                                        // 0x18f2dd8
IntTypeInfo<char> sChar("char", ".D");                           // 0x18f2e40
IntTypeInfo<short> sShort("short", ".F");
IntTypeInfo<int> sInt("int", ".H");
IntTypeInfo<long> sLong("long", ".J");
IntTypeInfo<signed char> sSignedChar("signed char", ".C");
IntTypeInfo<unsigned char> sUnsignedChar("unsigned char", ".E");
IntTypeInfo<unsigned short> sUnsignedShort("unsigned short", ".G");
IntTypeInfo<unsigned int> sUnsignedInt("unsigned int", ".I");
IntTypeInfo<unsigned long> sUnsignedLong("unsigned long", ".K");
BoolTypeInfo sBool;
FloatTypeInfo sFloat;
StringTypeInfo sString;
RTypeTypeInfo sRType;
RObjectTypeInfo sRObject;

// ArchiveTokenTypeInfo: registration 0xb65e60, Init 0xb65ec0, names 0xb65f20.
class ArchiveTokenTypeInfo final : public REnumType {
public:
    ArchiveTokenTypeInfo() { RTYPE_Register(&typeid(ArchiveToken), this, ".?AW4ArchiveToken@gpg@@"); }
    const char* GetName() const override { return "ArchiveToken"; }
    void Init() override {
        mSize = sizeof(ArchiveToken);
        AddEnum("OBJECT_TERMINATOR", kTokenEnd);
        AddEnum("NEW_OBJECT_TOKEN", kTokenNewObject);
        AddEnum("NULL_POINTER_TOKEN", kTokenNull);
        AddEnum("EXISTING_POINTER_TOKEN", kTokenExisting);
        AddEnum("OBJECT_START", kTokenObject);
        Finish();
    }
};
ArchiveTokenTypeInfo sArchiveToken;

// 0xb6fe20 / 0xb700d0: identical field layouts, different archive order.
template<class T> struct RectTypeInfo final : RType {
    using Rect = Rect2<T>;
    RectTypeInfo() { RTYPE_Register(&typeid(Rect), this, std::is_same_v<T, int> ? ".?AV?$Rect2@H@gpg@@" : ".?AV?$Rect2@M@gpg@@"); }
    const char* GetName() const override { return std::is_same_v<T, int> ? "Rect2i" : "Rect2f"; }
    void Init() override { // 0xb6fe80 / 0xb70130
        mSize = sizeof(Rect);
        auto* field = RTYPE_Of<T>();
        mFields.push_back({"x0", field, offsetof(Rect, x0)});
        mFields.push_back({"y0", field, offsetof(Rect, y0)});
        mFields.push_back({"x1", field, offsetof(Rect, x1)});
        mFields.push_back({"y1", field, offsetof(Rect, y1)});
        Finish();
    }
};

void RectLoadI(ReadArchive* a, void* obj, int, RRef*) { // 0xb6ffc0
    auto& r = *static_cast<Rect2i*>(obj);
    a->ReadInt(&r.x0); a->ReadInt(&r.y0);
    a->ReadInt(&r.x1); a->ReadInt(&r.y1);
}
void RectSaveI(WriteArchive* a, void* obj, int, RRef*) { // 0xb70000
    auto& r = *static_cast<Rect2i*>(obj);
    a->WriteInt(r.x0); a->WriteInt(r.y0);
    a->WriteInt(r.x1); a->WriteInt(r.y1);
}
void RectLoadF(ReadArchive* a, void* obj, int, RRef*) { // 0xb70270
    auto& r = *static_cast<Rect2f*>(obj);
    a->ReadFloat(&r.x0); a->ReadFloat(&r.x1);
    a->ReadFloat(&r.y0); a->ReadFloat(&r.y1);
}
void RectSaveF(WriteArchive* a, void* obj, int, RRef*) { // 0xb702b0
    auto& r = *static_cast<Rect2f*>(obj);
    // Each argument passes through x87 FLD/FSTP in this serializer. A signaling
    // NaN is quieted on save only, without changing its sign or other payload bits.
    auto write = [a](float v) {
        uint32_t bits;
        std::memcpy(&bits, &v, 4);
        if ((bits & 0x7fffffffu) > 0x7f800000u) {
            bits |= 0x00400000u;
            std::memcpy(&v, &bits, 4);
        }
        a->WriteFloat(v);
    };
    write(r.x0); write(r.x1);
    write(r.y0); write(r.y1);
}

RectTypeInfo<int> sRectI;
RectTypeInfo<float> sRectF;
SerSaveLoadHelper<Rect2i> sRectISerializer(RectLoadI, RectSaveI);
SerSaveLoadHelper<Rect2f> sRectFSerializer(RectLoadF, RectSaveF);

} // namespace
} // namespace gpg
