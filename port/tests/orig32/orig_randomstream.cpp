#include "bvser.h"
#include "../float_fixture.h"

using namespace bvser32;
struct MT { U mState[624]; int mIndex; };
struct Stream { MT mTwister; float mSpare; bool mHasSpare; };
static_assert(sizeof(MT) == 0x9c4 && sizeof(Stream) == 0x9cc);
static U floatRange, uintRange, mtType, streamType;
static void Check(bool result) { if (!result) std::abort(); }
static const char* Name(U t) {
    return reinterpret_cast<const char*>(Call(Slot(t, 3), {0, t}));
}
static void Type(U t) {
    U slots = 0;
    for (U i = 0; i < 6; ++i) if (Word(t + 0x48 + 4 * i)) slots |= 1u << i;
    U end = 0;
    Call(0x410c80, {P(&end), t + 0x38});
    U count = Call(0x411460, {t + 0x38});
    Check(end == Word(t + 0x3c) + 0x14 * count);
    std::printf("%s %u %u %x %d %d %u ", Name(t), Word(t + 8), Word(t + 12), slots,
                Word(t + 0x1c) != 0, Word(t + 0x14) != 0, count);
    for (U field = Word(t + 0x3c); field != end; field += 20) {
        const U name = Word(field);
        U copy[5];
        Call(0x411480, {P(copy), name}, {Word(field + 4), Word(field + 8)});
        Check(std::memcmp(copy, reinterpret_cast<void*>(field), 20) == 0);
        std::printf("%s %s %u %u %d %d ", reinterpret_cast<const char*>(name), Name(Word(field + 4)),
                    Word(field + 8), Word(field + 12), Word(field + 16) != 0,
                    Call(0xb5c7c0, {t}, {name}) == field);
    }
}

static Stream* Make(void* place, bool heap) {
    U ref[2];
    if (heap) Check(Call(0xb5cd20, {0, streamType, 0, 0, P(ref)}) == P(ref));
    else Check(Call(Word(streamType + 0x54), {}, {P(ref), P(place)}) == P(ref));
    Check(ref[1] == streamType && (heap ? ref[0] != 0 : ref[0] == P(place)));
    auto* obj = reinterpret_cast<Stream*>(ref[0]);
    if (obj) Check(!obj->mHasSpare);
    return obj;
}
static void Drop(Stream* s, bool heap) {
    Call(Word(streamType + (heap ? 0x50 : 0x5c)), {}, {P(s)});
}

static void Setup() {
    Redirect();
    Call(0xb5e800); Call(0xb5dff0); // float and unsigned int
    floatRange = Call(0x410810);
    uintRange = Call(0x410970);
    mtType = Call(0x411680);
    streamType = Call(0x411a70);
    Call(0x411c80); Call(0x411820);
    Call(0x4117f0); Call(0x411850);
    Call(0x4117f0);
    Call(0x411d00); Call(0x411c20);
    Call(0x411bf0); Call(0x411c50);
    Call(0x411bf0);
    Check(Lookup(0x151d824) == floatRange && Lookup(0x151d844) == uintRange);
    Check(Call(0x410c40) == Lookup(0x151d864));
    Check(Call(0x411d80) == mtType && Call(0x411da0) == streamType);
    Type(floatRange); Type(uintRange);
    Type(mtType); Type(streamType);
    U installed[25]{}, split[25]{};
    Call(0x411ce0, {P(installed)});
    Call(0x411d60, {P(split)});
    Call(0x411d70, {P(split)});
    for (unsigned i = 18; i < 24; ++i)
        Check(installed[i] == split[i] && installed[i] == Word(streamType + 4 * i));
    Call(0xb661b0);
    Type(mtType); Type(streamType);
    Check(!Make(nullptr, false));
    Drop(nullptr, true);
    auto* s = Make(nullptr, true);
    floats::Print(s->mTwister.mState);
    floats::Print(s->mTwister.mIndex);
    U ref[2];
    Check(Call(0x411f20, {P(s), 0, 0, 0, P(ref)}) == P(ref));
    Check(ref[0] == P(s) && ref[1] == streamType);
    Drop(s, true);
    // The original leaves the spare untouched when it clears the flag.
    Stream test{};
    test.mSpare = 17.5f;
    Check(Make(&test, false) == &test && test.mSpare == 17.5f);
    Drop(&test, false);
    std::putchar('\n');
}
static void Finish() {
    for (U t : {floatRange, uintRange, mtType, streamType}) Call(Slot(t, 2), {0, t}, {0});
}

static void Init(Stream& s, unsigned seed, bool defaultSeed) {
    // Deterministic initial storage for the spare the original does not set.
    s.mSpare = 0;
    Check(Call(defaultSeed ? 0x4114f0 : 0x411510, {seed, 0, P(&s)}) == P(&s));
}
static void ReSeed(Stream& s, unsigned seed, bool construct) {
    Call(construct ? 0x411570 : 0x411580, {seed, 0, P(&s)});
}
static void Copy(const Stream& s, Stream& out) {
    Check(Call(0x411880, {0, 0, P(&out)}, {P(&s)}) == P(&out));
}
static void Twist(Stream& s) { Call(0x4115c0, {0, 0, P(&s)}); }
static unsigned Next(Stream& s) { return Call(0x4114a0, {0, 0, P(&s)}); }
static unsigned Integer(Stream& s, unsigned low, unsigned high) {
    return Call(0x590ab0, {high, 0, P(&s), 0, 0, low});
}
static double Unit(Stream& s) { return CallF(0x411520, {0, 0, P(&s)}); }
static double Gaussian(Stream& s) { return CallF(0x4118c0, {0, 0, 0, 0, P(&s)}); }

static void Digest(const Stream& s, U* mt, U* stream, bool split) {
    alignas(8) U md5[24];
    Call(0xb7f3f0, {P(md5)});
    Call(0x411670, {P(&s), 0, 0, 0, P(md5)});
    Call(0xb7fcd0, {0, 0, 0, 0, P(md5), P(mt)});
    Call(0xb7f3f0, {P(md5)});
    if (split) {
        Call(0x411670, {P(&s), 0, 0, 0, P(md5)});
        Call(0x411ee0, {P(&s.mHasSpare), 0, 0, 0, P(md5)});
        if (s.mHasSpare) Call(0x411ef0, {P(&s.mSpare), 0, 0, 0, P(md5)});
    } else Call(0x411a20, {P(md5)}, {P(&s)});
    Call(0xb7fcd0, {0, 0, 0, 0, P(md5), P(stream)});
}

static void Write(FILE* file, Stream& s, unsigned mode) {
    Writer w(file);
    if (!mode) return w.Write(streamType, &s);
    Regs r{P(&s), 0, 0, 0, 0, P(&w)};
    if (mode < 3) {
        Call(mode == 1 ? 0x411f10 : 0x411f80, r);
        return;
    }
    if (mode == 3) Check(Call(0x4122e0, r, {P(&s), 0}) == P(&w));
    else if (mode == 4) Call(0x412370, {}, {P(&w), P(&s), 0});
    else Call(mode == 5 ? 0x411ed0 : 0x411f60, r);
    if (mode & 1) Check(Call(0x412320, {0, P(&s.mSpare), 0, 0, P(&w)}) == P(&w));
    else Call(0x411550, {0, P(&w), P(&s.mSpare)});
    Call(Slot(P(&w), 14), {0, P(&w)}, {s.mHasSpare});
}
static void Read(FILE* file, Stream& s, unsigned mode) {
    Reader r(file);
    if (!mode) return r.Read(streamType, &s);
    if (mode < 3) {
        Call(mode == 1 ? 0x411f00 : 0x411f70, {P(&r), P(&s)});
        return;
    }
    if (mode == 3) Check(Call(0x412290, {P(&r)}, {P(&s), 0}) == P(&r));
    else if (mode == 4) Call(0x412340, {0, 0, 0, 0, P(&r)}, {P(&s), 0});
    else Call(mode == 5 ? 0x411ec0 : 0x411f50, {P(&s), 0, 0, 0, 0, P(&r)});
    if (mode & 1) Check(Call(0x4122d0, {0, P(&s.mSpare), 0, 0, P(&r)}) == P(&r));
    else Call(0x411540, {0, P(&r), P(&s.mSpare)});
    Call(Slot(P(&r), 15), {0, P(&r)}, {P(&s.mHasSpare)});
}
#include "../randomstream_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 2048, "randomstream_orig.tmp");
}
