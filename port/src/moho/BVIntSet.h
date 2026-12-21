// Moho::BVIntSet: literal 64-bit port of the first class in the original exe (0x401220 .. 0x402f30).
// A set of unsigned integers stored as a bit vector: bit (i & 31) of word ((i >> 5) - mFirstWord).
//
// 32-bit layout (BVIntSetTypeInfo::Init, 0x401080, registers size 0x20):
//   +0x00 unsigned mFirstWord      index of the first stored 32-bit word
//   +0x04 (4 bytes)                not read or written by any function of the class; the copy constructor
//                                  (0x402dd0) does not copy it
//   +0x08 gpg::fastvector_n<unsigned, 2> mWords   (start, end, capacity, original, inline[2])
// The original's calling conventions are noted per function (the exe was built with link-time code generation, so
// arguments arrive in arbitrary registers); here they are ordinary members.
#pragma once
#include "gpg/fastvector.h"

namespace Moho {

class BVIntSet {
public:
    unsigned mFirstWord;
    unsigned mUnused04;
    gpg::fastvector_n<unsigned, 2> mWords;

    // {set, position}: what the exe passes around as an iterator (0x402ee0 begin, 0x402f00 end, 0x402f20 !=)
    struct Iterator {
        BVIntSet* mSet;
        unsigned mPos;
        bool operator!=(const Iterator& o) const { return mPos != o.mPos; }   // 0x402f20 compares positions only
    };

    BVIntSet();                                   // 0x402ec0  (ecx = this)
    BVIntSet(const BVIntSet& o);                  // 0x402dd0  (ecx = this, stack = &o)
    BVIntSet& operator=(const BVIntSet& other) {   // 0x5e7730: leave unused +4 alone
        mWords=other.mWords;
        mFirstWord=other.mFirstWord;
        return *this;
    }
    void ResetStorage();                          // 0x402df0  (ecx = this): mWords back to the inline buffer; mFirstWord untouched

    unsigned Max() const { return (static_cast<unsigned>(mWords.size()) + mFirstWord) << 5; }   // the "end" position used throughout
    Iterator begin();                             // 0x402ee0  (eax = this, esi = result)
    Iterator end();                               // 0x402f00  (ecx = this, eax = result)

    Iterator EraseRange(const Iterator& first, const Iterator& last);   // 0x401220 (esi = this, eax = &first, edx = &last, stack = result)
    int Count() const;                            // 0x4012e0  (stack = this)
    unsigned GetNext(unsigned pos) const;         // 0x401460  (eax = pos, edi = this)
    unsigned GetPrev(unsigned pos) const;         // 0x401500  (eax = pos, edx = this)  [no caller anywhere in the exe]
    void Trim();                                  // 0x401560  (stack = this)
    void EnsureBounds(unsigned lower, unsigned upper);   // 0x401630 (stack = this, lower; eax = upper)
    BVIntSet& AddAll(const BVIntSet& src);        // 0x401720  (stack = this, eax = &src)
    void Subtract(const BVIntSet& other);         // 0x401760  (esi = this, stack = &other)
    BVIntSet& IntersectWith(const BVIntSet& other);      // 0x4017c0 (stack = this, &other)
    bool Equals(const BVIntSet& other) const;     // 0x401900  (eax = this, ecx = &other); 0x401950 is its negation
    void AddRange(const BVIntSet& src, unsigned from, unsigned to);   // 0x402f30

    // Members whose code sits in the IdPool part of the exe (0x404560 .. 0x404730)
    struct InsertResult { Iterator mIt; bool mInserted; };            // 0x404610 / 0x404630 (pair of iterator and flag)
    bool empty() const { return mWords.empty(); }                     // 0x404730 (no words stored)
    bool Contains(unsigned pos) const;                                // 0x4045a0
    Iterator LowerBound(unsigned pos);                                // 0x404560: at pos if it is a member, else at the next member
    InsertResult Add(unsigned id);                                    // 0x404650
    bool Remove(unsigned id);                                         // 0x4046b0 (eax = this, stack = &src, from, &src, to)

    static void Union(BVIntSet* result, const BVIntSet& a, const BVIntSet& b);          // 0x401960 (stack = result, &a, &b)
    static void SymmetricDifference(BVIntSet* result, const BVIntSet& a, const BVIntSet& b);   // 0x401aa0
    static void Intersection(BVIntSet* result, const BVIntSet& a, const BVIntSet& b);   // 0x401be0
    static void Difference(BVIntSet* result, const BVIntSet& a, const BVIntSet& b);     // 0x401d60 (stack = result, edx = &a, esi = &b)

private:
    // The four static builders construct `result` in place exactly as the exe does (raw storage in, object out).
    struct Raw {};
    explicit BVIntSet(Raw) {}
};

// Installs the set, its serializer and its word vector in static-initializer order.
void BVINTSET_RegisterReflection();

} // namespace Moho
