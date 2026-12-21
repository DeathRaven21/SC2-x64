// Moho::BVIntSet: literal 64-bit port, function by function, of 0x401220 .. 0x402f30 of the original exe.
// Each function was transcribed from the Ghidra decomp (re/corpus.c) with the register arguments recovered from the
// disassembly. Control flow follows the original, including the places where it is not the obvious way to write it,
// because the differences are observable (e.g. Union does not trim, SymmetricDifference does).
#include "BVIntSet.h"
#include <cstring>

namespace Moho {

// 0x402ec0 (ecx = this)
BVIntSet::BVIntSet() : mFirstWord(0), mUnused04(0) {}          // [+0x04 is left untouched by the exe; zeroed here]

// 0x402dd0 (ecx = this, stack = &o): first word index, then the word vector (0x402d80)
BVIntSet::BVIntSet(const BVIntSet& o) : mFirstWord(o.mFirstWord), mUnused04(0), mWords(o.mWords) {}

// 0x402df0 (ecx = this)
void BVIntSet::ResetStorage() { mWords.ResetStorage(); }

// 0x402ee0 (eax = this, esi = result): position of the first member (GetNext from -1)
BVIntSet::Iterator BVIntSet::begin() { return Iterator{this, GetNext(0xffffffffu)}; }

// 0x402f00 (ecx = this, eax = result)
BVIntSet::Iterator BVIntSet::end() { return Iterator{this, Max()}; }

// 0x401220 (esi = this, eax = &first, edx = &last, stack = result): remove the members in [first, last),
// trim, and return an iterator at `last` clamped to the new end.
BVIntSet::Iterator BVIntSet::EraseRange(const Iterator& first, const Iterator& last) {
    unsigned lastPos = last.mPos;
    unsigned w0 = (first.mPos >> 5) - mFirstWord;
    unsigned w1 = (lastPos >> 5) - mFirstWord;
    unsigned b0 = first.mPos & 0x1f;
    unsigned b1 = lastPos & 0x1f;
    if (w0 == w1) {
        if (b1 != b0) mWords[w0] &= ((1u << b0) - 1u) | (0xffffffffu << b1);
    } else {
        mWords[w0] &= (1u << b0) - 1u;
        while (++w0, w0 < w1) mWords[w0] = 0;
        if (b1 != 0) mWords[w1] &= 0xffffffffu << b1;
    }
    Trim();
    unsigned e = Max();
    return Iterator{this, lastPos < e ? lastPos : e};
}

// 0x4012e0 (stack = this): number of members (bit count of every word; the exe unrolls the loop by two)
int BVIntSet::Count() const {
    int n = 0;
    for (const unsigned* p = mWords.mStart; p != mWords.mEnd; ++p) {
        unsigned v = *p;
        v = (v >> 1 & 0x55555555u) + (v & 0x55555555u);
        v = (v >> 2 & 0x33333333u) + (v & 0x33333333u);
        v = (v >> 4 & 0x0f0f0f0fu) + (v & 0x0f0f0f0fu);
        v = (v >> 8 & 0x00ff00ffu) + (v & 0x00ff00ffu);
        n += static_cast<int>((v & 0xffffu) + (v >> 16));
    }
    return n;
}

// 0x401460 (eax = pos, edi = this): smallest member greater than pos; Max() when there is none.
// pos = 0xffffffff asks for the first member.
unsigned BVIntSet::GetNext(unsigned pos) const {
    unsigned first = mFirstWord;
    unsigned count = static_cast<unsigned>(mWords.size());
    unsigned p = pos + 1u;
    if (p < (first << 5)) p = first << 5;
    unsigned w = (p >> 5) - first;
    if (count <= w) return (count + first) * 0x20u;
    const unsigned* ptr = mWords.mStart + w;
    unsigned bits = *ptr >> (p & 0x1f);
    if (bits == 0) {
        do {
            ++w; ++ptr;
            if (count <= w) return (count + first) * 0x20u;
            bits = *ptr;
        } while (bits == 0);
        p = (w + first) * 0x20u;
    }
    for (; (bits & 1u) == 0; bits >>= 1) ++p;
    return p;
}

// 0x401500 (eax = pos, edx = this). Nothing in the exe calls or points at this function. Transcribed as it is:
// the mask keeps the bits ABOVE pos - 1 in its word (0xfffffffe << bit), which looks like the complement of what a
// "previous member" search needs, so do not rely on it meaning that.
unsigned BVIntSet::GetPrev(unsigned pos) const {
    unsigned first = mFirstWord;
    unsigned q = pos - 1u;
    unsigned wi = (q >> 5) - first;
    const unsigned* p = mWords.mStart + wi;
    unsigned cl = q & 0x1f;
    unsigned bits = (0xfffffffeu << cl) & *p;
    if (bits == 0) {
        do { bits = p[-1]; --p; --wi; } while (bits == 0);
        q = ((first + wi) << 5) + 0x1fu;
        cl = 0x1f;
    }
    unsigned probe = (1u << cl) | (1u >> ((32 - cl) & 31));      // rol(1, cl)
    if ((bits & (1u << cl)) == 0) {
        do { --q; probe = (probe >> 1) | (probe << 31); } while ((bits & probe) == 0);   // ror(probe, 1)
    }
    return q;
}

// 0x401560 (stack = this): drop leading and trailing zero words. An all-zero set goes back to the inline buffer
// with mFirstWord = 0.
void BVIntSet::Trim() {
    unsigned count = static_cast<unsigned>(mWords.size());
    unsigned lead = 0;
    if (count != 0) {
        const unsigned* words = mWords.mStart;
        const unsigned* p = words;
        do {
            if (*p != 0) {
                if (lead < count && words[count - 1] == 0) {
                    const unsigned* q = words + (count - 1);
                    do { --q; --count; } while (*q == 0);
                }
                break;
            }
            ++lead; ++p;
        } while (lead < count);
        if (lead != 0) goto trim;
    }
    if (count == static_cast<unsigned>(mWords.size())) return;
trim:
    if (lead == count) {
        mWords.ResetStorage();
        mFirstWord = 0;
        return;
    }
    {
        unsigned* dst = mWords.mStart;
        unsigned* src = dst + lead;
        int n = static_cast<int>(count - lead);
        if (n > 0) memmove(dst, src, static_cast<size_t>(n) * 4);
        mWords.resize(count - lead, 0u);
        mFirstWord += lead;
    }
}

// 0x401630 (stack = this, lower; eax = upper): make sure the words covering [lower, upper) exist.
// An empty set starts at lower's word; otherwise words are added in front and/or behind.
void BVIntSet::EnsureBounds(unsigned lower, unsigned upper) {
    unsigned lw = lower >> 5;
    unsigned uw = (upper + 0x1fu) >> 5;
    if (mWords.mStart == mWords.mEnd) {
        if (lw < uw) {
            mFirstWord = lw;
            mWords.resize(uw - lw, 0u);
        }
        return;
    }
    unsigned first = mFirstWord;
    int n = static_cast<int>(mWords.size());
    unsigned front = lw < first ? first - lw : 0;
    unsigned back = first + static_cast<unsigned>(n) < uw ? uw - (first + static_cast<unsigned>(n)) : 0;
    if (back != 0 || front != 0) {
        mWords.resize(mWords.size() + back + front, 0u);
        if (front != 0) {
            if (n > 0) memmove(mWords.mStart + front, mWords.mStart, static_cast<size_t>(n) * 4);
            for (unsigned* p = mWords.mStart; p != mWords.mStart + front; ++p) *p = 0;      // 0x402230
            mFirstWord = lw;
        }
    }
}

// 0x401720 (stack = this, eax = &src): add every member of src. Returns *this.
BVIntSet& BVIntSet::AddAll(const BVIntSet& src) {
    unsigned e = src.Max();
    unsigned b = src.GetNext(0xffffffffu);
    AddRange(src, b, e);
    return *this;
}

// 0x401760 (esi = this, stack = &other): remove every member of other, then trim.
void BVIntSet::Subtract(const BVIntSet& other) {
    unsigned of = other.mFirstWord;
    unsigned tf = mFirstWord;
    unsigned w = tf;
    if (tf < of) w = of;
    unsigned hi = static_cast<unsigned>(other.mWords.size()) + of;
    unsigned te = static_cast<unsigned>(mWords.size()) + tf;
    if (te < hi) hi = te;
    for (; w < hi; ++w) mWords[w - mFirstWord] &= ~other.mWords[w - other.mFirstWord];
    Trim();
}

// 0x4017c0 (stack = this, &other): keep only the members also in other. The result is stored trimmed to the
// first and last non-zero word of the overlap; no overlap leaves an empty set with mFirstWord = 0.
BVIntSet& BVIntSet::IntersectWith(const BVIntSet& other) {
    unsigned of = other.mFirstWord;
    unsigned tf = mFirstWord;
    unsigned lo = tf;
    if (tf < of) lo = of;
    unsigned hi = static_cast<unsigned>(other.mWords.size()) + of;
    unsigned te = static_cast<unsigned>(mWords.size()) + tf;
    if (te < hi) hi = te;
    if (lo < hi) {
        const unsigned* pa = mWords.mStart + (lo - tf);
        const unsigned* pb = other.mWords.mStart + (lo - other.mFirstWord);
        do {
            if ((*pa & *pb) != 0) {
                if (lo < hi) {
                    pa = mWords.mStart + (hi - mFirstWord) - 1;
                    pb = other.mWords.mStart + (hi - other.mFirstWord) - 1;
                    for (;;) {
                        if ((*pb & *pa) != 0) {
                            if (lo < hi) {
                                unsigned out = 0;
                                unsigned w = lo;
                                do {
                                    unsigned ia = w - mFirstWord;
                                    unsigned ib = w - other.mFirstWord;
                                    ++w;
                                    mWords[out] = mWords[ia] & other.mWords[ib];
                                    ++out;
                                } while (w < hi);
                                mFirstWord = lo;
                                mWords.resize(hi - lo, 0u);
                                return *this;
                            }
                            break;
                        }
                        --hi; --pb; --pa;
                        if (hi <= lo) break;
                    }
                }
                break;
            }
            ++lo; ++pb; ++pa;
        } while (lo < hi);
    }
    mFirstWord = 0;
    mWords.ResetStorage();
    return *this;
}

// 0x401900 (eax = this, ecx = &other): same first word, same word count, same words.
// (Two sets with the same members but different untrimmed zero words compare unequal, as in the exe.)
bool BVIntSet::Equals(const BVIntSet& other) const {
    if (mFirstWord == other.mFirstWord) {
        unsigned n = static_cast<unsigned>(mWords.size());
        if (n == static_cast<unsigned>(other.mWords.size())) {
            for (unsigned i = 0; i < n; ++i)
                if (mWords[i] != other.mWords[i]) return false;
            return true;
        }
    }
    return false;
}

// 0x402f30 (eax = this, stack = &src, from, &src, to): add the members of src that lie in [from, to).
void BVIntSet::AddRange(const BVIntSet& src, unsigned from, unsigned to) {
    if (&src != this && from != to) {
        EnsureBounds(from, to);
        unsigned df = mFirstWord;
        unsigned sb = from & 0x1f;
        unsigned delta = src.mFirstWord - df;
        unsigned w0 = (from >> 5) - df;
        unsigned w1 = (to >> 5) - df;
        unsigned eb = to & 0x1f;
        if (w0 == w1) {
            unsigned mask = ((1u << eb) - 1u) & (0xffffffffu << sb);
            if (mask != 0) mWords[w0] |= src.mWords[w0 - delta] & mask;
        } else {
            mWords[w0] |= src.mWords[w0 - delta] & (0xffffffffu << sb);
            for (unsigned w = w0 + 1; w < w1; ++w) mWords[w] |= src.mWords[w - delta];
            if (eb != 0) mWords[w1] |= src.mWords[w1 - delta] & ((1u << eb) - 1u);
        }
    }
}

// 0x4045a0 (ecx = pos, edx = this)
bool BVIntSet::Contains(unsigned pos) const {
    unsigned w = (pos >> 5) - mFirstWord;
    if (w < static_cast<unsigned>(mWords.size())) return ((mWords[w] >> (pos & 0x1f)) & 1u) != 0;
    return false;
}

// 0x404560 (eax = pos, ecx = this, esi = result): iterator at pos when pos is a member, else at the next member
// (Max() when there is none).
BVIntSet::Iterator BVIntSet::LowerBound(unsigned pos) {
    unsigned w = (pos >> 5) - mFirstWord;
    if (!(w < static_cast<unsigned>(mWords.size())) || ((mWords[w] >> (pos & 0x1f)) & 1u) == 0) pos = GetNext(pos);
    return Iterator{this, pos};
}

// 0x404650 (stack = this, esi = id, edi = result): add one member; mInserted tells whether it was absent before.
BVIntSet::InsertResult BVIntSet::Add(unsigned id) {
    EnsureBounds(id, id + 1u);
    unsigned* p = mWords.mStart + ((id >> 5) - mFirstWord);
    unsigned bit = id & 0x1f;
    unsigned old = *p;
    *p = (1u << bit) | old;
    return InsertResult{Iterator{this, id}, ((~(old >> bit)) & 1u) != 0};
}

// 0x4046b0 (eax = id, edx = this): remove one member and trim; returns whether it was present.
// An id outside the stored words changes nothing (and does not trim).
bool BVIntSet::Remove(unsigned id) {
    unsigned w = (id >> 5) - mFirstWord;
    if (w < static_cast<unsigned>(mWords.size())) {
        unsigned bit = id & 0x1f;
        unsigned* p = mWords.mStart + w;
        unsigned old = *p;
        *p = ~(1u << bit) & old;
        Trim();
        return ((old >> bit) & 1u) != 0;
    }
    return false;
}

// 0x401960 (stack = result, &a, &b): a | b over [min first word, max end word). NOT trimmed.
void BVIntSet::Union(BVIntSet* result, const BVIntSet& a, const BVIntSet& b) {
    unsigned af = a.mFirstWord, bf = b.mFirstWord;
    unsigned lo = af;
    if (bf <= af) lo = bf;
    unsigned ae = static_cast<unsigned>(a.mWords.size()) + af;
    unsigned be = static_cast<unsigned>(b.mWords.size()) + bf;
    unsigned hi = ae;
    if (ae < be) hi = be;
    new (result) BVIntSet(Raw{});
    result->mFirstWord = lo;
    result->mWords.resize(hi - lo, 0u);
    for (unsigned w = a.mFirstWord; w < ae; ++w) result->mWords[w - lo] = a.mWords[w - a.mFirstWord];
    for (unsigned w = b.mFirstWord; w < be; ++w) result->mWords[w - lo] |= b.mWords[w - b.mFirstWord];
}

// 0x401aa0 (stack = result, &a, &b): a ^ b, trimmed.
void BVIntSet::SymmetricDifference(BVIntSet* result, const BVIntSet& a, const BVIntSet& b) {
    unsigned af = a.mFirstWord, bf = b.mFirstWord;
    unsigned lo = af;
    if (bf <= af) lo = bf;
    unsigned ae = static_cast<unsigned>(a.mWords.size()) + af;
    unsigned be = static_cast<unsigned>(b.mWords.size()) + bf;
    unsigned hi = ae;
    if (ae < be) hi = be;
    new (result) BVIntSet(Raw{});
    result->mFirstWord = lo;
    result->mWords.resize(hi - lo, 0u);
    for (unsigned w = a.mFirstWord; w < ae; ++w) result->mWords[w - lo] = a.mWords[w - a.mFirstWord];
    for (unsigned w = b.mFirstWord; w < be; ++w) result->mWords[w - lo] ^= b.mWords[w - b.mFirstWord];
    result->Trim();
}

// 0x401be0 (stack = result, &a, &b): a & b, stored from the first to the last non-zero word of the overlap;
// empty (mFirstWord = 0) when there is none.
void BVIntSet::Intersection(BVIntSet* result, const BVIntSet& a, const BVIntSet& b) {
    unsigned bf = b.mFirstWord, af = a.mFirstWord;
    unsigned lo = af;
    if (af < bf) lo = bf;
    unsigned hi = static_cast<unsigned>(b.mWords.size()) + bf;
    unsigned ae = static_cast<unsigned>(a.mWords.size()) + af;
    if (ae < hi) hi = ae;
    new (result) BVIntSet(Raw{});
    result->mFirstWord = 0;
    if (hi <= lo) return;
    const unsigned* pb = b.mWords.mStart + (lo - b.mFirstWord);
    const unsigned* pa = a.mWords.mStart + (lo - a.mFirstWord);
    do {
        if ((*pb & *pa) != 0) {
            if (hi <= lo) return;
            pb = b.mWords.mStart + (hi - b.mFirstWord) - 1;
            pa = a.mWords.mStart + (hi - a.mFirstWord) - 1;
            do {
                if ((*pa & *pb) != 0) {
                    if (hi <= lo) return;
                    result->mFirstWord = lo;
                    result->mWords.resize(hi - lo, 0u);
                    unsigned out = 0;
                    do {
                        result->mWords[out] = b.mWords[lo - b.mFirstWord] & a.mWords[lo - a.mFirstWord];
                        ++lo; ++out;
                    } while (lo < hi);
                    return;
                }
                --hi; --pa; --pb;
            } while (lo < hi);
            return;
        }
        ++lo; ++pa; ++pb;
    } while (lo < hi);
}

// 0x401d60 (stack = result, edx = &a, esi = &b): a minus b, trimmed. The result starts as a copy of a.
void BVIntSet::Difference(BVIntSet* result, const BVIntSet& a, const BVIntSet& b) {
    unsigned af = a.mFirstWord, bf = b.mFirstWord;
    unsigned w = af;
    if (af < bf) w = bf;
    unsigned hi = static_cast<unsigned>(a.mWords.size()) + af;
    unsigned be = static_cast<unsigned>(b.mWords.size()) + bf;
    if (be <= hi) hi = be;
    new (result) BVIntSet(a);                     // mFirstWord = a's, mWords copied (0x402d80)
    for (; w < hi; ++w) result->mWords[w - result->mFirstWord] &= ~b.mWords[w - b.mFirstWord];
    result->Trim();
}

} // namespace Moho
