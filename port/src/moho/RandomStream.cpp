#include "RandomStream.h"
#include "SimPrecision.h"
#include "../gpg/FloatMath.h"
#include "gpg/MD5.h"
#include <cmath>

namespace Moho {

void CMersenneTwister::Seed(unsigned seed) { // 0x411580 (eax = seed, edx = this)
    mState[0] = seed;
    for (unsigned i = 1; i < 624; ++i) {
        const unsigned previous = mState[i - 1];
        mState[i] = (previous ^ (previous >> 30)) * 0x6c078965u + i;
    }
    mIndex = 624;
    Twist();
}

void CMersenneTwister::Twist() { // 0x4115c0 (edx = this)
    // From word 227 onwards the tap points into the newly produced words.
    // On the last iteration the low 31 bits come from the new word zero.
    for (unsigned i = 0; i < 624; ++i) {
        const unsigned next = mState[i == 623 ? 0 : i + 1];
        const unsigned bits = (mState[i] & 0x80000000u) | (next & 0x7fffffffu);
        mState[i] = mState[i < 227 ? i + 397 : i - 227] ^ (bits >> 1)
                  ^ ((bits & 1) ? 0x9908b0dfu : 0);
    }
    mIndex = 0;
}

unsigned CMersenneTwister::Next() { // 0x4114a0 (edx = this)
    if (mIndex >= 624) Twist();
    unsigned word = mState[mIndex++];
    word ^= word >> 11;
    word ^= (word & 0xff3a58adu) << 7;
    word ^= (word & 0xffffdf8cu) << 15;
    return word ^ (word >> 18);
}

void CMersenneTwister::AddToDigest(gpg::MD5Context& md5) const {
    // 0x411670 hashes exactly 0x9c0 bytes. The index is omitted.
    md5.Update(mState, sizeof(mState));
}

CRandomStream::CRandomStream(const CRandomStream& other)
    : mTwister(other.mTwister), mSpare(gpg::LoadX87(other.mSpare)), mHasSpare(other.mHasSpare) {}

namespace {
// 0x4123b0. FYL2X with FLDLN2 produces the extended-precision result
// consumed by the multiply at 0x4119ed. With the original 53-bit precision
// setting, scaling by -2 rounds that result to double precision.
double NaturalLog(float x) {
    double result;
    __asm__ volatile("flds %1\n\tfldln2\n\tfxch %%st(1)\n\tfyl2x\n\tfstpl %0"
                     : "=m"(result) : "m"(x) : "st", "st(1)");
    return result;
}
} // namespace

double CRandomStream::Gaussian() { // 0x4118c0 (esi = this)
    if (mHasSpare) {
        mHasSpare = false;
        return mSpare;
    }

    // At 0x411950 and 0x4119b1 the worker rounds the scaled
    // integer before subtracting one. Small changes here persist in
    // mSpare even for shots with zero spin or spread.
    const bool single=SimPrecision::Single();
    auto draw=[&]() {
        const auto value=mTwister.Next();
        if (single) return float(value)*0x1p-31f-1.f;
        return float(value*0x1p-31-1.);
    };
    float x, y, radius;
    do {
        x = draw();
        y = draw();
        radius = y * y + x * x;
    } while (radius >= 1.0f);
    // A zero radius passes the original test. Both paths store the
    // scale before FSQRT (0x4123f0), and then use the caller's precision.
    if (single) {
        const float scale=float(NaturalLog(radius)*-2.)/radius;
        const float factor=std::sqrt(scale);
        mHasSpare=true;
        mSpare=y*factor;
        return x*factor;
    }
    const float scale = static_cast<float>((NaturalLog(radius) * -2.0) / radius);
    const double factor = std::sqrt(static_cast<double>(scale));
    mHasSpare = true;
    mSpare = static_cast<float>(y * factor);
    return x * factor;
}

void CRandomStream::AddToDigest(gpg::MD5Context& md5) const { // 0x411a20
    mTwister.AddToDigest(md5);
    md5.Update(&mHasSpare, 1);
    if (mHasSpare) md5.Update(&mSpare, 4);
}

} // namespace Moho
