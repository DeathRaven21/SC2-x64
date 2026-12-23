#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace wordops {
using U=std::uint32_t;
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    U seed=0xaf4350;
    for (U i=0;i<n;++i) {
        seed=seed*1664525+1013904223;
        U data[3]={~seed,seed^0x0000ffffu,seed^0xffff0000u};
        std::printf("%08x ",Probe::LowByte(seed));
        Probe::Empty(data+1);
        std::printf("%08x %08x %08x ",data[0],data[1],data[2]);
        Probe::Assign(data+1,i<2?0u-i:seed);
        std::printf("%08x %08x %08x",data[0],data[1],data[2]);
        U words[33];
        for (U j=0;j<33;++j) words[j]=seed+0x11a92281u*j;
        U count=i%17,from=1+seed%(32-count),to=1+(seed>>8)%(32-count);
        Probe::Copy(words+to,words+from,count,i%8);
        for (auto word:words) std::printf(" %08x",word);
        Probe::Fill(words+from,count,i%7?seed:0,i%6);
        for (auto word:words) std::printf(" %08x",word);
        Probe::Store(data+1,i%19==18?0:seed^i,i%19);
        std::printf(" %08x %08x %08x",data[0],data[1],data[2]);
        Probe::Pair(data,seed,i&1,(i&2)!=0);
        std::printf(" %08x %08x %08x",data[0],data[1],data[2]);
        U size=i%32,first=seed%(size+1),last=first+(seed>>16)%(size-first+1);
        Probe::Erase(words+1,size,first,last,(i&4)!=0,(i&32)!=0);
        std::printf(" %u",size);
        for (auto word:words) std::printf(" %08x",word);
        std::puts("");
    }
    return 0;
}
} // namespace wordops
