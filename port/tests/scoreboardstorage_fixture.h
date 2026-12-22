#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace scoreboardstorage {
using U=std::uint32_t;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"storage %d\n",line);std::abort(); }
}
inline U Bits(float value) { U bits;std::memcpy(&bits,&value,4);return bits; }
inline void Entry(int key,U player,U interval) {
    std::printf(" %d:%u/%x",key,player,interval);
}
inline void Size(U count,U capacity) { std::printf(" %u/%u",count,capacity); }
inline void Item(U token) { std::printf(" %u",token); }
constexpr U limit=40;

template<class T> int Run(int argc,char** argv) {
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        T board(i);
        std::printf("%u",i);
        U state=i*374761393u+11;
        auto next=[&] { state=state*1664525u+1013904223u; return state>>9; };
        U n=next()%limit;
        for (U j=0;j<n;++j) {
            int key=int(next()%39)-19;
            if (i%6==0) key=int(j)-18;
            if (i%6==1) key=18-int(j);
            if (i%6==2) key=j%2?-int(j):int(j);
            U at=j%3==0?j:(i%4==0?0:next()%(j+1));
            bool alias=j && (i+j)%3==2;
            board.InsertOrder(j,at,alias?next()%j:j,next()%9==0);
            board.Set(key,j,float(int(next()%501)-250)*.125f);
        }
        board.Order();
        for (U j=0;j<5;++j) {
            int key=int(next()%41)-20;
            U hint=next()%(board.Count()+1);
            board.Hint(hint,key,j,float(int(next()%257)-128)*.5f);
        }
        board.Dump();
        U first=next()%(board.Count()+1),last=next()%(board.Count()+1);
        if (first>last) std::swap(first,last);
        if (i%5==1) first=0;
        if (i%7==5) last=board.Count();
        board.Erase(first,last);
        board.Dump();
        std::putchar('\n');
    }
    T::Limits();
    return 0;
}
} // namespace scoreboardstorage
