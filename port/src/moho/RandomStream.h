#pragma once
#include <cstdint>

namespace gpg { struct MD5Context; }

namespace Moho {

// The simulation generator seeds and twists immediately. Its 624 state
// words and the signed index are both part of the save format.
class CMersenneTwister {
public:
    unsigned mState[624];
    int mIndex;

    explicit CMersenneTwister(unsigned seed = 5489) { Seed(seed); } // 0x411570
    void Seed(unsigned seed);                 // 0x411580
    void Twist();                             // 0x4115c0
    unsigned Next();                          // 0x4114a0
    // Half-open interval. A zero width still consumes a word.
    unsigned Integer(unsigned low, unsigned high) { // 0x590ab0
        auto product = std::uint64_t(Next()) * (high - low);
        return low + unsigned(product >> 32);
    }
    double Unit() { return Next() * 0x1p-32; } // 0x411520, x87 return value
    void AddToDigest(gpg::MD5Context& md5) const; // 0x411670
};

class CRandomStream {
public:
    CMersenneTwister mTwister;
    // The original constructors clear just the flag. Give an unused spare
    // a defined value since the archive always writes it, even before use.
    float mSpare = 0.0f;
    bool mHasSpare = false;

    CRandomStream() = default; // 0x4114f0
    explicit CRandomStream(unsigned seed) : mTwister(seed) {} // 0x411510
    CRandomStream(const CRandomStream& other); // 0x411880
    CRandomStream& operator=(const CRandomStream&) = default;
    double Gaussian(); // 0x4118c0, returns the result before the caller rounds it
    void AddToDigest(gpg::MD5Context& md5) const; // 0x411a20
};

void RANDOM_RegisterReflection();

} // namespace Moho
