#include "BVIntSet.h"
#include "gpg/Archive.h"
#include "gpg/Str.h"

namespace gpg {

template<class T> struct RFastVectorType;

// The word vector has a second vtable at 0x133a7a4. Its indexed interface
// receives the vector itself, including when it is a BVIntSet inline vector.
template<> struct RFastVectorType<unsigned> final : RType, RIndexed {
    using Words = fastvector<unsigned>;

    RFastVectorType() { RTYPE_Register(&typeid(Words), this, ".?AV?$fastvector@I@gpg@@"); } // 0x4022f0
    const char* GetName() const override {                       // 0x401ed0
        static const auto name = STR_Printf("fastvector<%s>", RTYPE_Of<unsigned>()->GetName());
        return name.c_str();
    }
    void Init() override {                                       // 0x401f70
        mSize = sizeof(Words);
        mVersion = 1;
        mSerLoad = Load;
        mSerSave = Save;
    }
    std::string GetLexical(const RRef& ref) const override {      // 0x401f90
        return STR_Printf("%s, size=%d", RType::GetLexical(ref).c_str(), GetCount(ref.mObj));
    }
    const RIndexed* IsIndexed() const override { return this; }   // 0x402020
    int GetCount(void* obj) const override {                      // 0x402030
        return int(static_cast<Words*>(obj)->size());
    }
    void SetCount(void* obj, unsigned n) const override {         // 0x402040
        static_cast<Words*>(obj)->resize(n, 0u);
    }
    RRef SubscriptIndex(void* obj, int i) const override {        // 0x402070, 0x402260, 0x402410
        // Both type_info operands are unsigned, so the dynamic lookup's
        // static-type shortcut is always taken.
        return REF_MakeDynamic(static_cast<Words*>(obj)->begin() + i);
    }
    static void Load(ReadArchive* a, void* obj, int, RRef*) {     // 0x402130
        auto& words = *static_cast<Words*>(obj);
        unsigned count = 0;
        a->ReadUInt(&count);
        words.resize(count, 0u);
        for (unsigned i = 0; i < count; ++i) a->ReadUInt(&words[i]);
    }
    static void Save(WriteArchive* a, void* obj, int, RRef*) {    // 0x402180
        const auto& words = *static_cast<const Words*>(obj);
        const auto count = unsigned(words.size());
        a->WriteUInt(count);
        for (unsigned i = 0; i < count; ++i) a->WriteUInt(words[i]);
    }
};

} // namespace gpg

namespace Moho {

struct BVIntSetTypeInfo final : gpg::RType {
    BVIntSetTypeInfo() { gpg::RTYPE_Register(&typeid(BVIntSet), this, ".?AVBVIntSet@Moho@@"); } // 0x401020
    const char* GetName() const override { return "BVIntSet"; }           // 0x401090
    void Init() override {                                               // 0x401080
        mSize = sizeof(BVIntSet);
        Finish();
    }
};

// The set's own version is zero. The word vector is a separate object with
// its own type handle and version. Neither path trims zero words.
struct BVIntSetSerializer final : gpg::SerSaveLoadHelper<BVIntSet> {
    using Words = gpg::fastvector<unsigned>;
    BVIntSetSerializer() : SerSaveLoadHelper(Load, Save) {} // 0x401170, Init at 0x4020e0
    static void Load(gpg::ReadArchive* a, void* obj, int, gpg::RRef*) { // 0x401150, 0x4025c0
        auto& set = *static_cast<BVIntSet*>(obj);
        a->ReadUInt(&set.mFirstWord);
        gpg::RRef owner;
        a->Read(gpg::RTYPE_Of<Words>(), static_cast<Words*>(&set.mWords), &owner);
    }
    static void Save(gpg::WriteArchive* a, void* obj, int, gpg::RRef*) { // 0x401160, 0x402620
        auto& set = *static_cast<BVIntSet*>(obj);
        a->WriteUInt(set.mFirstWord);
        gpg::RRef owner;
        a->Write(gpg::RTYPE_Of<Words>(), static_cast<Words*>(&set.mWords), &owner);
    }
};

void BVINTSET_RegisterReflection() {
    static BVIntSetTypeInfo type;
    static BVIntSetSerializer serializer;
    static gpg::RFastVectorType<unsigned> words;
}

} // namespace Moho
