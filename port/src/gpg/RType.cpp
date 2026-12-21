// gpg reflection core: literal 64-bit port. See include/gpg/RType.h.
#include "gpg/RType.h"
#include "gpg/Str.h"
#include "gpg/Sort.h"
#include <algorithm>
#include <cstring>
#include <map>
#include <utility>

namespace gpg {

extern int gRTypeBuiltinAnchor;      // RTypeBuiltin.cpp: keeps the built-in types in every program that uses the registry


namespace {

// Key order of the registry (0xb60d00, 0xb5f120): a null key sorts first, the rest by type_info::before.
struct TypeInfoBefore {
    bool operator()(const std::type_info* a, const std::type_info* b) const {
        if (!a) return b != nullptr;
        if (!b) return false;
        return a->before(*b);
    }
};
// 0xefddd2 compares the strings at type_info + 9, skipping the leading
// dot. Keep the initialization order independent of host RTTI mangling.
struct InitKey {
    const std::type_info* native;
    std::string original;

    bool operator<(const InitKey& other) const {
        if (!native || !other.native) return !native && other.native;
        if (original.empty() != other.original.empty()) return other.original.empty();
        if (original.empty()) return native->before(*other.native);
        return original < other.original;
    }
};

// Key order of the by-name map (0xb5c050): strcmp.
struct NameLess {
    bool operator()(const char* a, const char* b) const { return strcmp(a, b) < 0; }
};

using TypeMap = std::map<const std::type_info*, RType*, TypeInfoBefore>;
using NameMap = std::map<const char*, RType*, NameLess>;

// 0xb5c170: the registry, 0x18f9660 (created on first use).
TypeMap& GetTypeMap() { static TypeMap sMap; gRTypeBuiltinAnchor = 1; return sMap; }
std::map<InitKey,RType*>& InitOrder() { static std::map<InitKey,RType*> order; return order; }
// 0xb5c8a0: types by name, 0x18f9654.
NameMap& GetNameMap() { static NameMap sMap; return sMap; }
// 0xb5c960: types in the order they were initialised, 0x18f966c.
std::vector<RType*>& GetTypeList() { static std::vector<RType*> sList; return sList; }

void InitOnce(RType* type) {
    if (!type->mInitStarted) {
        type->mInitStarted = true;
        type->Init();
        type->RegisterName();
        type->mInitFinished = true;
    }
}

} // namespace

void RTYPE_Register(const std::type_info* info, RType* type) {
    RTYPE_Register(info, type, nullptr);
}

void RTYPE_Register(const std::type_info* info, RType* type, const char* originalName) {
    auto& map = GetTypeMap();
    if (map.find(info) != map.end()) return;
    if (originalName && *originalName == '.') ++originalName;
    InitKey key{info, originalName ? originalName : ""};
    // A second host type representing the same original descriptor
    // resolves to the first registration, just like the x86 registry.
    auto entry = InitOrder().emplace(std::move(key), type);
    map.emplace(info, entry.first->second);
}

RType* RTYPE_Lookup(const std::type_info* info) {
    TypeMap& map = GetTypeMap();
    TypeMap::iterator it = map.find(info);
    if (it == map.end()) return nullptr;
    RType* type = it->second;
    InitOnce(type);
    return type;
}

void RTYPE_InitAll() {
    // The original looks every key up again and would report "Unable to lookup type" for a key it cannot find,
    // which cannot happen while it walks the same map.
    // A type may register another type while its initializer runs. Use
    // the live ordered map so later keys join the same pass.
    for (auto& entry : InitOrder()) InitOnce(entry.second);
}

RType* RTYPE_FindNamed(const char* name) {
    if (!name) return nullptr;
    NameMap& map = GetNameMap();
    NameMap::iterator it = map.find(name);
    return it == map.end() ? nullptr : it->second;
}

int RTYPE_NamedCount() { return static_cast<int>(GetNameMap().size()); }
RType* RTYPE_At(int index) { return GetTypeList()[static_cast<size_t>(index)]; }
const std::vector<RType*>& RTYPE_GetList() { return GetTypeList(); }

RType::RType() {}
RType::~RType() {}

RType* RType::GetClass() const {
    static RType* sType = nullptr;                       // 0x18c9764
    if (!sType) sType = RTYPE_Lookup(&typeid(RType));
    return sType;
}

RRef RType::GetDerivedObjectRef() {
    RRef r;
    r.mObj = this;
    r.mType = GetClass();
    return r;
}

std::string RType::GetLexical(const RRef& ref) const { return STR_Printf("%s at 0x%p", GetName(), ref.mObj); }
bool RType::SetLexical(const RRef&, const char*) const { return false; }
const RIndexed* RType::IsIndexed() const { return nullptr; }
const RIndexed* RType::IsPointer() const { return nullptr; }
const void* RType::IsEnumType() const { return nullptr; }
void RType::Init() {}

void RType::Finish() {
    // 0xb5c6e0 calls 0xb63e40. Ordering of equal names affects lookup.
    Sort(mFields.begin(), mFields.end(),
         [](const RField& a, const RField& b) { return strcmp(a.mName, b.mName) < 0; });   // 0xb5c6a0
}

void RType::AddBase(const RField& base) {
    mBases.push_back(base);
    // The count is read again on every pass, as in the original (a type given itself as base would never finish).
    for (unsigned i = 0; i < base.mType->mFields.size(); i++) {
        RField f = base.mType->mFields[i];
        f.mOffset += base.mOffset;
        mFields.push_back(f);
    }
}

const RField* RType::GetFieldNamed(const char* name) const {
    unsigned lo = 0, hi = static_cast<unsigned>(mFields.size());
    while (lo < hi) {
        unsigned mid = (lo + hi) >> 1;
        int c = strcmp(name, mFields[mid].mName);
        if (c < 0) hi = mid;
        else if (c > 0) lo = mid + 1;
        else return &mFields[mid];
    }
    return nullptr;
}

bool RType::IsDerivedFrom(const RType* base, int* offset) const {
    if (this == base) {
        if (offset) *offset = 0;
        return true;
    }
    bool found = false;
    for (unsigned i = 0; i < mBases.size(); i++) {
        if (mBases[i].mType->IsDerivedFrom(base, offset) && !found) {
            if (!offset) return true;
            *offset += mBases[i].mOffset;
            found = true;
        }
    }
    return found;
}

void RType::RegisterName() {
    GetNameMap()[GetName()] = this;
    GetTypeList().push_back(this);
}

RType* RTYPE_CachedLookup(RTypeCacheEntry* cache, const std::type_info* info) {
    int i = 0;
    RType* type = nullptr;
    for (;;) {
        const RTypeCacheEntry& e = cache[i];
        if (e.mInfo == info || (e.mInfo && info && *e.mInfo == *info)) {
            type = e.mType;
            break;
        }
        if (i == 2) {
            type = RTYPE_Lookup(info);
            break;
        }
        i += 2;
    }
    if (i > 0) {
        for (int k = i; k >= 1; k--) cache[k] = cache[k - 1];
        cache[0].mInfo = info;
        cache[0].mType = type;
    }
    return type;
}

RRef REF_UpcastStatic(const RRef& source, const RType* target) {
    RRef r;
    if (source.mType == target) return source;
    if (!source.mObj) {
        r.mType = const_cast<RType*>(target);
        return r;
    }
    unsigned count = static_cast<unsigned>(source.mType->mBases.size());
    for (unsigned i = 0; i < count; i++) {
        const RField& b = source.mType->mBases[i];
        RRef sub;
        sub.mObj = static_cast<char*>(source.mObj) + b.mOffset;
        sub.mType = b.mType;
        RRef got = REF_UpcastStatic(sub, target);
        if (got.mObj) return got;
    }
    return r;
}

bool STR_ParseNumber(const char* text, const char* end, int* out) {
    bool negative = false;
    if (*text == '-') { negative = true; text++; }
    int value = 0, base = 10;
    if (*text == '0') {
        if (text[1] == 'x') { base = 16; text += 2; }
        else base = 8;
    }
    char c = *text;
    for (;;) {
        int digit;
        if (static_cast<unsigned char>(c - '0') <= 9) digit = c - '0';
        else if (static_cast<unsigned char>(c - 'a') <= 25 || c == 'A') digit = c - 0x57;
        else return false;
        if (digit >= base) return false;
        value = static_cast<int>(static_cast<unsigned>(base) * static_cast<unsigned>(value) + static_cast<unsigned>(digit));
        c = *++text;
        if (c == 0 || text == end) break;
    }
    *out = negative ? static_cast<int>(0u - static_cast<unsigned>(value)) : value;
    return true;
}

std::string REnumType::GetLexical(const RRef& ref) const {
    int value = *static_cast<const int*>(ref.mObj);
    for (unsigned i = 0; i < mEnums.size(); i++)
        if (mEnums[i].mValue == value) return std::string(mEnums[i].mName);
    // 0x63a240 + 0x4d0e40: a reference to the local copy as an int, printed by the int type.
    RRef asInt;
    asInt.mObj = &value;
    asInt.mType = RTYPE_Lookup(&typeid(int));
    return asInt.mType->GetLexical(asInt);
}

bool REnumType::SetLexical(const RRef& ref, const char* text) const {
    unsigned result = 0;
    for (;;) {
        const char* bar = strchr(text, '|');
        const char* end = bar ? bar : text + strlen(text);
        if (mPrefix && strncmp(text, mPrefix, strlen(mPrefix)) == 0) text += strlen(mPrefix);
        unsigned value = 0;
        bool named = false;
        for (unsigned i = 0; i < mEnums.size(); i++) {
            size_t n = static_cast<size_t>(end - text);
            if (_strnicmp(text, mEnums[i].mName, n) == 0 && mEnums[i].mName[n] == 0) {
                value = static_cast<unsigned>(mEnums[i].mValue);
                named = true;
                break;
            }
        }
        if (!named) {
            int parsed = 0;
            if (!STR_ParseNumber(text, end, &parsed)) return false;
            value = static_cast<unsigned>(parsed);
        }
        result |= value;
        if (!bar) {
            *static_cast<unsigned*>(ref.mObj) = result;
            return true;
        }
        text = bar + 1;
    }
}

const char* REnumType::StripPrefix(const char* text) const {
    if (!mPrefix) return text;
    if (strncmp(text, mPrefix, strlen(mPrefix)) == 0) text += strlen(mPrefix);
    return text;
}

void REnumType::AddEnum(const char* name, int value) {
    REnumValue v;
    v.mValue = value;
    v.mName = name;
    mEnums.push_back(v);
}

bool REnumType::GetEnumValue(const char* name, int* out) const {
    for (unsigned i = 0; i < mEnums.size(); i++)
        if (_stricmp(mEnums[i].mName, name) == 0) { *out = mEnums[i].mValue; return true; }
    return false;
}

BadRefCast::BadRefCast(const char* prefix, const char* text)
    : std::runtime_error(std::string(prefix ? prefix : "type error: ") + text) {}

BadRefCast::BadRefCast(const char* prefix, const char* from, const char* to)
    : std::runtime_error(std::string(prefix ? prefix : "type error: can't convert ") + from + " to " + to) {}

} // namespace gpg
