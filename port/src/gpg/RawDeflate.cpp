#include "RawDeflate.h"
#include "gpg/ZLibOutputFilterStream.h"
#include <algorithm>
#include <cstring>

namespace gpg {
namespace {
// RFC 1951 values. Element i in lengths corresponds to symbol 257+i.
constexpr int Length[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
constexpr int Distance[] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,
                            513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
constexpr int Order[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
int LenExtra(int i) { return i == 28 ? 0 : std::max(0,i/4-1); }
int DistExtra(int i) { return std::max(0,i/2-1); }

struct Code {
    int length = 0;
    unsigned bits = 0;
};

// Canonical Huffman codes in transmission order (0xcbc1f0).
template<size_t N>
struct Alphabet {
    Code code[N]{};
    int size = 0;
    void Assign() {
        unsigned next[16]{}, count[16]{};
        for (int i = 0; i < size; ++i)
            if (code[i].length) ++count[code[i].length];
        for (int k = 1; k <= 15; ++k) next[k] = 2*(next[k-1]+count[k-1]);
        for (int i = 0; i < size; ++i) {
            auto& c = code[i];
            if (!c.length) continue;
            unsigned bits = next[c.length]++;
            for (int k = 0; k < c.length; ++k, bits >>= 1)
                c.bits = 2*c.bits + (bits & 1);
        }
    }
    // 0xcbb9b0, 0xcbbd50, 0xcbbee0. Keep the original equal-weight
    // ordering (right child wins depth ties) and length overflow repair.
    void Build(const std::array<int,N>& weights, int limit) {
        struct Node { int weight, depth, parent, length; };
        Node nodes[2*N]{};
        int heap[N+1], order[2*N], n = 0, used = 0;
        for (int i = 0; i < int(N); ++i) {
            if (weights[i]) {
                nodes[i].weight = weights[i];
                heap[++n] = i;
                size = i+1;
            }
        }
        while (n < 2) {
            int i = size <= 2 ? size++ : 0;
            nodes[i].weight = 1;
            heap[++n] = i;
        }
        auto first = [&](int a, int b) {
            return nodes[a].weight < nodes[b].weight ||
                   (nodes[a].weight == nodes[b].weight && nodes[a].depth <= nodes[b].depth);
        };
        auto down = [&](int i) {
            int top = heap[i];
            while (i*2 <= n) {
                int j = i*2;
                if (j < n && first(heap[j+1],heap[j])) ++j;
                if (first(top,heap[j])) break;
                heap[i] = heap[j];
                i = j;
            }
            heap[i] = top;
        };
        for (int i = n/2; i; --i) down(i);
        int parent = int(N);
        while (n > 1) {
            int a = heap[1];
            heap[1] = heap[n--];
            down(1);
            int b = heap[1];
            order[used++] = a;
            order[used++] = b;
            nodes[a].parent = nodes[b].parent = parent;
            nodes[parent].weight = nodes[a].weight + nodes[b].weight;
            nodes[parent].depth = 1 + std::max(nodes[a].depth,nodes[b].depth);
            heap[1] = parent++;
            down(1);
        }
        int excess = 0, counts[16]{};
        for (int j = used-1; j >= 0; --j) {
            int i = order[j];
            int len = nodes[nodes[i].parent].length+1;
            if (len > limit) { ++excess; len = limit; }
            nodes[i].length = len;
            if (i < size) {
                ++counts[len];
                code[i].length = len;
            }
        }
        if (excess) {
            while (excess > 0) {
                int len = limit-1;
                while (!counts[len]) --len;
                --counts[len];
                counts[len+1] += 2;
                --counts[limit];
                excess -= 2;
            }
            int at = 0;
            for (int len = limit; len; --len) {
                for (int k = 0; k < counts[len]; ++k) {
                    while (order[at] >= size) ++at;
                    code[order[at++]].length = len;
                }
            }
        }
        Assign();
    }
    int Cost(const int* histogram, int n) const {
        int total = 0;
        for (int i = 0; i < n; ++i) total += histogram[i]*code[i].length;
        return total;
    }
};

struct Fixed {
    Alphabet<288> lit;
    Alphabet<32> dist;
    Fixed() {
        lit.size = 288;
        for (int i = 0; i < 288; ++i) lit.code[i].length = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        dist.size = 32;
        for (auto& c : dist.code) c.length = 5;
        lit.Assign();
        dist.Assign();
    }
};

struct Run { int symbol, bits, extra; };

// 0xcbc380 and 0xcbca20: the two alphabets are run-length encoded separately.
void DescribeTree(const Code* codes, int count, std::vector<Run>& runs) {
    for (int i = 0; i < count;) {
        int value = codes[i].length;
        int n = 1;
        while (i+n < count && codes[i+n].length == value) ++n;
        i += n;
        if (value) {
            runs.push_back({value,0,0});
            --n;
        }
        while (n >= 3) {
            int take = std::min(n, value ? 6 : 138);
            if (value) runs.push_back({16,take-3,2});
            else if (take <= 10) runs.push_back({17,take-3,3});
            else runs.push_back({18,take-11,7});
            n -= take;
        }
        while (n-- > 0) runs.push_back({value,0,0});
    }
}

} // namespace

RawDeflate::RawDeflate(ZLibOutputFilterStream& stream) : mStream(stream) {
    mTokens.reserve(Window);
    mBytes.reserve(65536);
}

void RawDeflate::Bits(unsigned v, unsigned n) {
    mBits |= v << mBitCount;
    mBitCount += n;
    // A full 16-bit word stays pending until another bit comes in.
    if (mBitCount > 16) {
        mBytes.push_back(uint8_t(mBits));
        mBytes.push_back(uint8_t(mBits >> 8));
        mBitCount -= 16;
        mBits >>= 16;
    }
}
void RawDeflate::Align() {
    if (mBitCount) mBytes.push_back(uint8_t(mBits));
    if (mBitCount > 8) mBytes.push_back(uint8_t(mBits >> 8));
    mBitCount = mBits = 0;
}
void RawDeflate::Drain(bool tail, bool finish) {
    size_t start = 0;
    while (start + 1024 <= mBytes.size()) {
        mStream.Forward(mBytes.data()+start,1024);
        start += 1024;
    }
    if (finish) mStream.mEnded = true;
    if (tail) {
        if (mBytes.size() > start) mStream.Forward(mBytes.data()+start,unsigned(mBytes.size()-start));
        mBytes.clear();
    } else if (start) mBytes.erase(mBytes.begin(),mBytes.begin()+start);
}

void RawDeflate::Stored(int length, bool final) { // 0xcbaff0
    Bits(final,3);
    Align();
    unsigned n = unsigned(length);
    mBytes.push_back(uint8_t(n));
    mBytes.push_back(uint8_t(n >> 8));
    mBytes.push_back(uint8_t(~n));
    mBytes.push_back(uint8_t(~n >> 8));
    if (length) mBytes.insert(mBytes.end(),mWindow+mBlock,mWindow+mBlock+length);
}

void RawDeflate::Block(bool final) { // 0xcbb5f0
    ++mLiterals[256];
    static const Fixed fixed;
    Alphabet<286> literal;
    Alphabet<30> dist;
    Alphabet<19> lengths;
    literal.Build(mLiterals,15);
    dist.Build(mDistances,15);
    std::vector<Run> runs;
    DescribeTree(literal.code,literal.size,runs);
    DescribeTree(dist.code,dist.size,runs);
    std::array<int,19> freq{};
    int extra = 0;
    for (auto r : runs) {
        ++freq[r.symbol];
        extra += r.extra;
    }
    lengths.Build(freq,7);
    int num = 19;
    while (num > 4 && !lengths.code[Order[num-1]].length) --num;
    int header = 14 + 3*num + extra + lengths.Cost(freq.data(),19);
    int payload = 3;
    for (int i = 0; i < 29; ++i) payload += LenExtra(i)*mLiterals[257+i];
    for (int i = 0; i < 30; ++i) payload += DistExtra(i)*mDistances[i];
    int dynamicBytes = (payload + header + literal.Cost(mLiterals.data(),286)
                        + dist.Cost(mDistances.data(),30) + 7)/8;
    int fixedBytes = (payload + fixed.lit.Cost(mLiterals.data(),286)
                      + fixed.dist.Cost(mDistances.data(),30) + 7)/8;
    if (mBlock >= 0 && mPos-mBlock + 4 <= std::min(dynamicBytes,fixedBytes)) {
        Stored(mPos-mBlock,final);
    } else {
        auto symbol = [&](Code c) { Bits(c.bits,c.length); };
        bool useFixed = fixedBytes <= dynamicBytes;
        Bits((useFixed ? 2 : 4) + final, 3);
        if (!useFixed) {
            Bits(literal.size-257,5);
            Bits(dist.size-1,5);
            Bits(num-4,4);
            for (int i = 0; i < num; ++i) Bits(lengths.code[Order[i]].length,3);
            for (auto r : runs) {
                symbol(lengths.code[r.symbol]);
                Bits(r.bits,r.extra);
            }
        }
        auto* lits = useFixed ? fixed.lit.code : literal.code;
        auto* dists = useFixed ? fixed.dist.code : dist.code;
        for (auto token : mTokens) {
            symbol(lits[token.symbol]);
            if (token.symbol >= 257) {
                Bits(token.lengthBits,LenExtra(token.symbol-257));
                symbol(dists[token.distanceSymbol]);
                Bits(token.distanceBits,DistExtra(token.distanceSymbol));
            }
        }
        symbol(lits[256]);
        if (final) Align();
    }
    mLiterals.fill(0);
    mDistances.fill(0);
    mTokens.clear();
    mBlock = mPos;
}

void RawDeflate::Slide() { // 0xcb7880
    std::memcpy(mWindow,mWindow+Window,Window);
    mPos -= Window;
    mBlock -= Window;
    mMatch -= Window;
    for (auto& p : mHead) p = uint16_t(p >= Window ? p - Window : 0);
    for (auto& p : mPrevious) p = uint16_t(p >= Window ? p - Window : 0);
}
int RawDeflate::Insert() {
    const uint8_t* p = mWindow + mPos;
    int h = ((p[0]<<10) ^ (p[1]<<5) ^ p[2]) & 32767;
    int other = mHead[h];
    mPrevious[mPos & (Window-1)] = uint16_t(other);
    mHead[h] = uint16_t(mPos);
    return other;
}
int RawDeflate::Longest(int candidate, int previousLength) { // 0xcb8120
    int attempts = previousLength >= 8 ? 32 : 128;
    int limit = std::max(mPos-MaxDistance,0);
    int best = previousLength;
    int cap = std::min(mAvailable,258);
    const uint8_t* here = mWindow+mPos;
    while (best < cap) {
        const uint8_t* past = mWindow+candidate;
        if (here[best] == past[best] && here[best-1] == past[best-1]) {
            int k = 0;
            while (k < cap && here[k] == past[k]) ++k;
            if (k > best) {
                best = k;
                mMatch = candidate;
                if (k >= 128) break;
            }
        }
        candidate = mPrevious[candidate & (Window-1)];
        if (candidate <= limit || !--attempts) break;
    }
    return std::min(best,cap);
}

void RawDeflate::Literal(uint8_t value) {
    ++mLiterals[value];
    mTokens.push_back({value,0,0,0});
}
void RawDeflate::Match(int length, int distance) {
    int a = int(std::upper_bound(Length,Length+29,length)-Length)-1;
    int b = int(std::upper_bound(Distance,Distance+30,distance)-Distance)-1;
    ++mLiterals[257+a];
    ++mDistances[b];
    mTokens.push_back({uint16_t(257+a),uint16_t(length-Length[a]),
                       uint16_t(b),uint16_t(distance-Distance[b])});
}

// 0xcb8620. One-byte lazy matching. Positions in the last two bytes of a
// sync flush are never put back into the match chains on the next call.
void RawDeflate::Encode(const uint8_t* input, unsigned length, int flush) {
    int previousFlush = mLastFlush;
    mLastFlush = flush;
    if (!length && flush <= previousFlush && flush != 4) return;
    auto checkBlock = [&] {
        if (mTokens.size() == Window-1) {
            Block(false);
            Drain(false);
        }
    };
    for (;;) {
        if (mAvailable < Look) {
            if (mPos >= Window*2-Look) Slide();
            unsigned take = std::min(length,unsigned(Window*2-mPos-mAvailable));
            if (take) {
                std::memcpy(mWindow+mPos+mAvailable,input,take);
                mAvailable += take;
                input += take;
                length -= take;
            }
            if (mAvailable < Look && !flush) { Drain(true); return; }
            if (!mAvailable) break;
        }
        int head = mAvailable >= 3 ? Insert() : 0;
        int prevLen = mLength, prevMatch = mMatch;
        mLength = 2;
        if (head && prevLen < 16 && mPos-head <= MaxDistance) {
            mLength = Longest(head,prevLen);
            if (mLength == 3 && mPos-mMatch > 4096) mLength = 2;
        }
        if (prevLen >= 3 && mLength <= prevLen) {
            Match(prevLen,mPos-1-prevMatch);
            int lastInsert = mPos + mAvailable-3;
            mAvailable -= prevLen-1;
            for (int k = 0; k < prevLen-2; ++k) {
                ++mPos;
                if (mPos <= lastInsert) Insert();
            }
            ++mPos;
            mDeferred = false;
            mLength = 2;
            checkBlock();
        } else {
            if (mDeferred) {
                Literal(mWindow[mPos-1]);
                checkBlock();
            }
            mDeferred = true;
            ++mPos;
            --mAvailable;
        }
    }
    if (mDeferred) {
        Literal(mWindow[mPos-1]);
        mDeferred = false;
    }
    // 0xcb6ced..0xcb6e97. When a sync flush exhausts the caller's 1 KiB
    // window, the next call flushes an empty fixed block before the marker.
    if (flush == 4) {
        Block(true);
    } else {
        for (;;) {
            Block(false);
            if (mBytes.size() >= 1024) {
                Drain(false);
                continue;
            }
            Stored(0,false);
            if (mBytes.size() < 1024) break;
            Drain(false);
        }
    }
    Drain(true,flush == 4);
}

} // namespace gpg
