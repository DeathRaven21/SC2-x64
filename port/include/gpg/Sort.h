#pragma once
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <utility>

namespace gpg {
namespace sort_detail {

// The 32-bit library chooses a particular order for equivalent keys. Curve
// samples with identical X coordinates make that order observable. The same
// sort is instantiated for reflected fields and material indices.
template<class It,class Less>
void Median(It a,It b,It c,Less less) {                                        // 0x56ba70
    if (less(*b,*a)) std::iter_swap(a,b);
    if (less(*c,*b)) std::iter_swap(b,c);
    if (less(*b,*a)) std::iter_swap(a,b);
}

template<class It,class Less>
std::pair<It,It> Partition(It first,It last,Less less) {                       // 0x56b0c0
    It mid=first+(last-first)/2;
    It tail=last-1;
    if (tail-first>40) {                                                      // 0x56b6e0
        const auto step=(last-first)/8;
        Median(first,first+step,first+2*step,less);
        Median(mid-step,mid,mid+step,less);
        Median(tail-2*step,tail-step,tail,less);
        Median(first+step,mid,tail-step,less);
    } else Median(first,mid,tail,less);

    // [lo,hi) contains the pivot and its equivalents. Scan outward, then
    // rotate the equal range when one side runs out before the other.
    It lo=mid,hi=mid+1;
    while (first<lo && !less(lo[-1],*lo) && !less(*lo,lo[-1])) --lo;
    while (hi<last && !less(*hi,*lo) && !less(*lo,*hi)) ++hi;
    It l=lo,r=hi;
    for (;;) {
        while (r!=last) {
            if (!less(*lo,*r)) {
                if (less(*r,*lo)) break;
                if (hi!=r) std::iter_swap(hi,r);
                ++hi;
            }
            ++r;
        }
        while (l!=first) {
            if (!less(l[-1],*lo)) {
                if (less(*lo,l[-1])) break;
                --lo;
                if (lo!=l-1) std::iter_swap(lo,l-1);
            }
            --l;
        }
        if (l==first) {
            if (r==last) return {lo,hi};
            if (hi!=r) std::iter_swap(lo,hi);
            std::iter_swap(lo,r);
            ++lo;
            ++hi;
            ++r;
        } else if (r==last) {
            --l;
            --lo;
            if (l!=lo) std::iter_swap(l,lo);
            std::iter_swap(lo,--hi);
        } else std::iter_swap(--l,r++);
    }
}

template<class It,class Less>
void AdjustHeap(It first,std::ptrdiff_t pos,std::ptrdiff_t count,
                typename std::iterator_traits<It>::value_type value,Less less) {
    const auto root=pos;                                                      // 0x56bb60
    while (pos<count/2) {
        auto child=pos*2+1;
        if (child+1<count && !less(first[child+1],first[child])) ++child;
        first[pos]=std::move(first[child]);
        pos=child;
    }
    while (pos>root) {                                                        // 0x56bcf0
        const auto parent=(pos-1)/2;
        if (!less(first[parent],value)) break;
        first[pos]=std::move(first[parent]);
        pos=parent;
    }
    first[pos]=std::move(value);
}

template<class It,class Less>
void PopHeap(It first,It last,Less less) {                                     // 0x56bd60
    auto value=std::move(*--last);
    *last=std::move(*first);
    AdjustHeap(first,0,last-first,std::move(value),less);
}

template<class It,class Less>
void SortRange(It first,It last,std::ptrdiff_t budget,Less less) {             // 0x56a650
    while (last-first>32) {
        if (budget<=0) {
            for (auto i=(last-first)/2;i>0;--i)                               // 0x56b7e0
                AdjustHeap(first,i-1,last-first,std::move(first[i-1]),less);
            while (last-first>1) PopHeap(first,last--,less);                   // 0x56b850
            return;
        }
        auto part=Partition(first,last,less);
        budget=budget/2+budget/4;
        if (part.first-first<last-part.second) {
            SortRange(first,part.first,budget,less);
            first=part.second;
        } else {
            SortRange(part.second,last,budget,less);
            last=part.first;
        }
    }
    if (first==last) return;
    for (It p=first+1;p!=last;++p) {                                          // 0x56b900
        auto value=std::move(*p);
        It slot=p;
        while (slot!=first && less(value,slot[-1])) {
            *slot=std::move(slot[-1]);
            --slot;
        }
        *slot=std::move(value);
    }
}
} // namespace sort_detail

template<class It,class Less>
void Sort(It first,It last,Less less) {
    if (first!=last) sort_detail::SortRange(first,last,last-first,less);
}
} // namespace gpg
