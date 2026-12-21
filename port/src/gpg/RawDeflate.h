#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace gpg {
class ZLibOutputFilterStream;

// SC2's 0xcb59a0 parameters only: raw deflate, 14-bit window, level 6,
// memLevel 8, default strategy. Current zlib encodes some blocks differently.
class RawDeflate {
public:
    explicit RawDeflate(ZLibOutputFilterStream& stream);
    void Encode(const uint8_t* input, unsigned length, int flush);
private:
    static constexpr int Window = 16384;
    static constexpr int Look = 262;
    static constexpr int MaxDistance = Window - Look;
    struct Token {
        uint16_t symbol, lengthBits, distanceSymbol, distanceBits;
    };
    ZLibOutputFilterStream& mStream;
    uint8_t mWindow[Window * 2]{};
    uint16_t mHead[32768]{}, mPrevious[Window]{};
    int mPos = 0, mAvailable = 0, mBlock = 0;
    int mMatch = 0, mLength = 2;
    bool mDeferred = false;
    int mLastFlush = 0;
    std::vector<Token> mTokens;
    std::array<int,286> mLiterals{};
    std::array<int,30> mDistances{};

    unsigned mBits = 0, mBitCount = 0;
    std::vector<uint8_t> mBytes;
    void Bits(unsigned value, unsigned n);
    void Align();
    void Drain(bool tail, bool finish = false);
    void Stored(int length, bool final);
    void Block(bool final);
    void Slide();
    int Insert();
    int Longest(int candidate, int previousLength);
    void Literal(uint8_t value);
    void Match(int length, int distance);
};
} // namespace gpg
