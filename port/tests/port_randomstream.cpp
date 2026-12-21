#include "../src/moho/RandomStream.h"
#include "../src/moho/SMinMax.h"
#include "../src/gpg/FloatMath.h"
#include "gpg/Archive.h"
#include "gpg/MD5.h"
#include "float_fixture.h"
#include <new>

using Stream = Moho::CRandomStream;
using MT = Moho::CMersenneTwister;
static_assert(sizeof(MT) == 0x9c4 && sizeof(Stream) == 0x9cc);
static gpg::RType *mtType, *streamType;

static void Type(gpg::RType* t) {
    unsigned slots = 0;
    for (unsigned i = 0; i < 6; ++i) if (t->mFuncs[i]) slots |= 1u << i;
    std::printf("%s %d %d %x %d %d %zu ", t->GetName(), t->mSize, t->mVersion, slots,
                t->mSerLoad != nullptr, t->mSerSave != nullptr, t->mFields.size());
    for (const auto& field : t->mFields) {
        std::printf("%s %s %d %d %d %d ", field.mName, field.mType->GetName(), field.mOffset,
                    field.mV, field.mDesc != nullptr, t->GetFieldNamed(field.mName) == &field);
    }
}

static Stream* Make(void* place, bool heap) {
    gpg::RRef ref;
    if (heap) ref = streamType->NewRef();
    else {
        using Fn = gpg::RRef* (*)(gpg::RRef*, void*);
        if (reinterpret_cast<Fn>(streamType->mFuncs[3])(&ref, place) != &ref) std::abort();
    }
    if (ref.mType != streamType || (heap ? !ref.mObj : ref.mObj != place)) std::abort();
    auto* obj = static_cast<Stream*>(ref.mObj);
    if (obj && (obj->mSpare != 0 || obj->mHasSpare)) std::abort();
    return obj;
}
static void Drop(Stream* s, bool heap) {
    using Fn = void (*)(void*);
    reinterpret_cast<Fn>(streamType->mFuncs[heap ? 2 : 5])(s);
}

static void Setup() {
    Moho::MINMAX_RegisterReflection();
    Moho::RANDOM_RegisterReflection();
    Type(gpg::RTYPE_Of<Moho::SMinMax<float>>());
    Type(gpg::RTYPE_Of<Moho::SMinMax<unsigned>>());
    mtType = gpg::RTYPE_Of<MT>();
    streamType = gpg::RTYPE_Of<Stream>();
    Type(mtType); Type(streamType);
    gpg::SER_RunHelpers();
    Type(mtType); Type(streamType);
    if (Make(nullptr, false)) std::abort();
    Drop(nullptr, true);
    auto* s = Make(nullptr, true);
    floats::Print(s->mTwister.mState);
    floats::Print(s->mTwister.mIndex);
    if (gpg::REF_MakeDynamic(s).mType != streamType) std::abort();
    Drop(s, true);
    std::putchar('\n');
}
static void Finish() {}

static void Init(Stream& s, unsigned seed, bool defaultSeed) {
    if (defaultSeed) new (&s) Stream;
    else new (&s) Stream(seed);
}
static void ReSeed(Stream& s, unsigned seed, bool construct) {
    if (construct) new (&s.mTwister) MT(seed);
    else s.mTwister.Seed(seed);
}
static void Copy(const Stream& s, Stream& out) { new (&out) Stream(s); }
static void Twist(Stream& s) { s.mTwister.Twist(); }
static unsigned Next(Stream& s) { return s.mTwister.Next(); }
static unsigned Integer(Stream& s, unsigned low, unsigned high) {
    return s.mTwister.Integer(low,high);
}
static double Unit(Stream& s) { return s.mTwister.Unit(); }
static double Gaussian(Stream& s) { return s.Gaussian(); }
static void Digest(const Stream& s, uint32_t* a, uint32_t* b, bool) {
    gpg::MD5Context d;
    d.Init(); s.mTwister.AddToDigest(d); d.Final(a);
    d.Init(); s.AddToDigest(d); d.Final(b);
}

static void Write(FILE* f, Stream& s, unsigned mode) {
    gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{}, f));
    if (mode == 0) return a.Write(streamType, &s, nullptr);
    if (mode < 3) return streamType->mSerSave(&a, &s, 0, nullptr);
    if (mode < 5) a.Write(mtType, &s.mTwister, nullptr);
    else mtType->mSerSave(&a, &s.mTwister, 0, nullptr);
    a.WriteFloat(gpg::LoadX87(s.mSpare));
    a.WriteBool(s.mHasSpare);
}
static void Read(FILE* f, Stream& s, unsigned mode) {
    gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{}, f));
    if (mode == 0) return a.Read(streamType, &s, nullptr);
    if (mode < 3) return streamType->mSerLoad(&a, &s, 0, nullptr);
    if (mode < 5) a.Read(mtType, &s.mTwister, nullptr);
    else mtType->mSerLoad(&a, &s.mTwister, 0, nullptr);
    a.ReadFloat(&s.mSpare);
    a.ReadBool(&s.mHasSpare);
}
#include "randomstream_script.inc"

int main(int argc, char** argv) {
    return Run(argc > 1 ? std::atoi(argv[1]) : 2048, "randomstream_port.tmp");
}
