#include "RandomStream.h"
#include "../gpg/FloatMath.h"
#include "gpg/Archive.h"
#include <new>

namespace Moho {

struct CMersenneTwisterTypeInfo final : gpg::RType {
    CMersenneTwisterTypeInfo() { // 0x411680
        gpg::RTYPE_Register(&typeid(CMersenneTwister), this, ".?AVCMersenneTwister@Moho@@");
    }
    const char* GetName() const override { return "CMersenneTwister"; } // 0x4116f0
    void Init() override { // 0x4116e0
        mSize = sizeof(CMersenneTwister);
        Finish();
    }
};

struct CMersenneTwisterSerializer final : gpg::SerSaveLoadHelper<CMersenneTwister> {
    CMersenneTwisterSerializer() : SerSaveLoadHelper(Load, Save) {} // 0x4117f0, Init 0x411cb0
    static void Load(gpg::ReadArchive* a, void* obj, int, gpg::RRef*) { // 0x4117b0, 0x412130
        auto& mt = *static_cast<CMersenneTwister*>(obj);
        for (unsigned& word : mt.mState) a->ReadUInt(&word);
        a->ReadInt(&mt.mIndex);
    }
    static void Save(gpg::WriteArchive* a, void* obj, int, gpg::RRef*) { // 0x4117d0, 0x412170
        const auto& mt = *static_cast<const CMersenneTwister*>(obj);
        for (unsigned word : mt.mState) a->WriteUInt(word);
        a->WriteInt(mt.mIndex);
    }
};

struct CRandomStreamTypeInfo final : gpg::RType {
    CRandomStreamTypeInfo() { gpg::RTYPE_Register(&typeid(CRandomStream), this, ".?AVCRandomStream@Moho@@"); } // 0x411a70
    const char* GetName() const override { return "CRandomStream"; } // 0x411b00
    void Init() override { // 0x411ad0
        mSize = sizeof(CRandomStream);
        mFuncs[0] = reinterpret_cast<void*>(&New);
        mFuncs[3] = reinterpret_cast<void*>(&Construct);
        mFuncs[2] = reinterpret_cast<void*>(&Delete);
        mFuncs[5] = reinterpret_cast<void*>(&Destroy);
        Finish();
    }
    // The stream has no virtual functions, so 0x411f90 uses the static type.
    static gpg::RRef* New(gpg::RRef* out) { // 0x411dc0
        *out = gpg::REF_MakeDynamic(new CRandomStream);
        return out;
    }
    static void Delete(void* p) { delete static_cast<CRandomStream*>(p); } // 0x411e20
    static gpg::RRef* Construct(gpg::RRef* out, void* place) { // 0x411e40
        auto* stream = place ? new (place) CRandomStream : nullptr;
        *out = gpg::REF_MakeDynamic(stream);
        return out;
    }
    static void Destroy(void* p) { static_cast<CRandomStream*>(p)->~CRandomStream(); } // 0x411e90
};

struct CRandomStreamSerializer final : gpg::SerSaveLoadHelper<CRandomStream> {
    CRandomStreamSerializer() : SerSaveLoadHelper(Load, Save) {} // 0x411bf0, Init 0x411d30
    static void Load(gpg::ReadArchive* a, void* obj, int, gpg::RRef*) { // 0x411bc0, 0x4121b0
        auto& stream = *static_cast<CRandomStream*>(obj);
        gpg::RRef owner;
        a->Read(gpg::RTYPE_Of<CMersenneTwister>(), &stream.mTwister, &owner);
        a->ReadFloat(&stream.mSpare);
        a->ReadBool(&stream.mHasSpare);
    }
    static void Save(gpg::WriteArchive* a, void* obj, int, gpg::RRef*) { // 0x411bd0, 0x412220
        auto& stream = *static_cast<CRandomStream*>(obj);
        gpg::RRef owner;
        a->Write(gpg::RTYPE_Of<CMersenneTwister>(), &stream.mTwister, &owner);
        a->WriteFloat(gpg::LoadX87(stream.mSpare));
        a->WriteBool(stream.mHasSpare);
    }
};

void RANDOM_RegisterReflection() {
    static CMersenneTwisterTypeInfo mt;
    static CMersenneTwisterSerializer mtSerializer;
    static CRandomStreamTypeInfo stream;
    static CRandomStreamSerializer streamSerializer;
}

} // namespace Moho
