#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <vector>

namespace appstats {
using U=std::uint32_t;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"app stats %u line %d\n",trial,line);std::abort(); }
}
constexpr const char* names[]{
    "Heap_Address Space_Commit","Heap_Address Space_Reserve","Heap_Address Space_Free",
    "Heap_Address Space_Regions","Heap_Address Space_Allocations","Heap_Reserved","Heap_Committed",
    "Heap_Total","Heap_InSmallBlocks","Heap_InUse","Heap_TotalCheck"
};
struct Region { U allocation,bytes,state; };
inline std::vector<Region> Regions(U seed) {
    std::vector<Region> output;
    U remain=0x80000000u;
    constexpr U flags[]{0x1000,0x2000,0x10000,0,0x1000,0x2000,0x10000};
    for (U i=0;i<seed%20;++i) {
        U bytes=1+((seed+7)*(i+41)*219u)%0x4000000u;
        U id=i%3?U(0x4000+i/4):0;
        output.push_back({id,bytes,flags[(seed+i)%7]});
        remain-=bytes;
    }
    output.push_back({seed%2?0u:7u,remain,flags[(seed/7)%7]});
    output.push_back({8,8192,0x2000});
    return output;
}
inline void Item(int type,int mode,int count,const char* data) {
    std::printf(" %d.%d.%d.%s",type,mode,count,data);
}
template<class T> int Run(int argc,char** argv) {
    T target;
    constexpr int units[]{0,1,1023,1024,1025,10239,10240,10241,102399,102400,102401,
        1048575,1048576,1048577,10485760,104857600,1073741823,1073741824,2147483647};
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        int size=units[trial%19];
        for (int bytes:{size,-size,int(0x80000000u),int(trial*1437265031u),int(trial*311u)-332199})
            std::printf(" %s",target.Size(bytes).c_str());
        target.Update(Regions(trial));
        for (U i=0;i<5;++i) target.Dump(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace appstats
