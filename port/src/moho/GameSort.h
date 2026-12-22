#pragma once
#include <algorithm>
#include <functional>
#include <iterator>
#include <utility>

namespace Moho {
namespace detail {
// Preserve the executable's partition swaps. Equal keys can change the
// placement selected by a search or the unit assigned to a formation slot.
// The comments below give the SMassInfo instantiation's addresses.
template<class It>
struct GameSortMoves {
    // Some original instantiations use different instructions for the
    // two halves of a swap. The default keeps the ordinary iterator order.
    static void Swap(It a,It b,bool=false) { std::iter_swap(a,b); }
    template<class T> static void Copy(It dest,T&& src) { *dest=std::forward<T>(src); }
    static void Shift(It first,It last,It dest) { std::copy_backward(first,last,dest); }
};

template<class It,class Compare,class Moves=GameSortMoves<It>>
struct GameSorter {
    using Value=typename std::iterator_traits<It>::value_type;
    Compare less;

    void Median3(It a,It b,It c) {                                              // 0x651540
        if (less(*b,*a)) Moves::Swap(a,b,true);
        if (less(*c,*b)) Moves::Swap(b,c,true);
        if (less(*b,*a)) Moves::Swap(a,b,true);
    }

    void Median(It first,It middle,It last) {                                   // 0x651240
        if (last-first<=40) {
            Median3(first,middle,last);
            return;
        }
        auto step=(last-first+1)/8;
        Median3(first,first+step,first+2*step);
        Median3(middle-step,middle,middle+step);
        Median3(last-2*step,last-step,last);
        Median3(first+step,middle,last-step);
    }

    std::pair<It,It> Partition(It first,It last) {                               // 0x650d60
        It lo=first+(last-first)/2,hi=lo+1;
        Median(first,lo,last-1);
        while (lo>first && !less(*(lo-1),*lo) && !less(*lo,*(lo-1))) --lo;
        while (hi<last && !less(*hi,*lo) && !less(*lo,*hi)) ++hi;
        It left=lo,right=hi;
        for (;;) {
            // Collect ties in [lo,hi) while scanning outwards.
            while (right<last && !less(*right,*lo)) {
                if (!less(*lo,*right)) Moves::Swap(hi++,right);
                ++right;
            }
            while (left>first && !less(*lo,*(left-1))) {
                --left;
                if (!less(*left,*lo)) Moves::Swap(--lo,left);
            }
            if (left==first && right==last) return {lo,hi};
            if (left==first) {
                if (hi!=right) Moves::Swap(lo,hi);
                ++hi;
                Moves::Swap(lo++,right++);
            } else if (right==last) {
                Moves::Swap(--left,--lo);
                Moves::Swap(lo,--hi);
            } else Moves::Swap(--left,right++,true);
        }
    }

    void Sift(It first,int i,int count,Value value) {                        // 0x651630, 0x651790
        int top=i;
        while (i<count/2) {
            int child=i*2+1;
            if (child+1<count && !less(first[child+1],first[child])) ++child;
            Moves::Copy(first+i,first[child]);
            i=child;
        }
        while (i>top && less(first[(i-1)/2],value)) {
            Moves::Copy(first+i,first[(i-1)/2]);
            i=(i-1)/2;
        }
        Moves::Copy(first+i,value);
    }

    void PopHeap(It first,It last) {                                          // 0x6518c0
        if (last-first<=1) return;
        Value tail=*--last;
        Moves::Copy(last,*first);
        Sift(first,0,int(last-first),tail);
    }

    void HeapSort(It first,It last) {                                           // 0x651360, 0x6513d0
        int n=int(last-first);
        for (int i=n/2;i-->0;) Sift(first,i,n,first[i]);
        while (n>1) PopHeap(first,first+n--);
    }

    void Sort(It first,It last,int budget) {
        while (last-first>32) {
            if (budget<=0) {
                HeapSort(first,last);
                return;
            }
            auto [lo,hi]=Partition(first,last);
            budget=budget/2+budget/4;
            if (lo-first<last-hi) {
                Sort(first,lo,budget);
                first=hi;
            } else {
                Sort(hi,last,budget);
                last=lo;
            }
        }
        if (first==last) return;
        for (It i=first+1;i<last;++i) {                                         // 0x651450
            auto value=*i;
            It hole=i;
            if (less(value,*first)) {
                Moves::Shift(first,i,i+1);                                // 0x651860
                hole=first;
            } else {
                while (hole>first && less(value,*(hole-1))) {
                    Moves::Copy(hole,*(hole-1));
                    --hole;
                }
            }
            *hole=value;
        }
    }
};
} // namespace detail

template<class It,class Compare=std::less<>>
void GameSort(It first,It last,int budget,Compare compare={}) {
    if (first!=last) detail::GameSorter<It,Compare>{compare}.Sort(first,last,budget);
}
} // namespace Moho
