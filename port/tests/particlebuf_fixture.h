#pragma once
#include <algorithm>

namespace particles {
using device_test::Trace;
using device_test::Require;
using U=std::uint32_t;

static U memory[3][8];
static bool mapFailed;
static void* Map(U id,U first,U bytes,U flags) {
    Trace('L',id,first,bytes,flags);
    auto slot=(id-1)%3;
    if (slot==1 && mapFailed) return nullptr;
    std::fill_n(memory[slot],8,0xccccccccu);
    return memory[slot];
}
static void Unmap(U id) {
    Trace('U',id);
    auto slot=(id-1)%3;
    if (slot!=1) floats::Print(memory[slot]);
}

struct Case {
    U capacity,offset,n;
    int first,count;
    unsigned action;
};

void Test(const Case& c);
inline int Run(int argc,char** argv) {
    int cases=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random r{0x4baf90};
    for (int i=0;i<cases;++i) {
        Case c{r.Next()%1000,r.Next()%1000,r.Next()%500,int(r.Next()%700),int(r.Next()%700),r.Next()%6};
        switch (i%10) {
        case 0: c.capacity=0; break;
        case 1: c.first=int(c.capacity); break;
        case 2: c.first=-8; break;
        case 3: c.count=-1; break;
        case 4: c.count=0; break;
        case 5: c.offset=r.Next(); c.n=r.Next(); break;
        case 6: c.capacity=~0u; break;
        default: break;
        }
        mapFailed=(i%7)==2;
        sheets::nextId=0;
        Test(c);
        std::puts("");
    }
    return 0;
}
} // namespace particles
