#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

namespace driverthread {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Script {
    U trial;
    bool Numa() const { return trial%13!=7; }
    bool Other() const { return (trial/3)&1; }
    bool Version(U& platform,U& major,U& minor,const wchar_t*& pack) {
        std::printf(" V");
        const U choices[]{4,5,5,5,5,5,6,10,10,10};
        major=choices[trial%10];
        minor=major==5 ? trial%10==1 ? 0:trial%10==2 ? 2:1 : 0;
        platform=trial%11 ? 2:1;
        pack=trial%10==3 ? L"Service Pack 1" : trial%10==4 ? L"Service Pack 2":L"";
        return trial%17!=1;
    }
    U Allowed() {
        std::printf(" M");
        const U masks[]{0x1,0xff,0xcc,0x36,0x80000001,0xf0001001,0x40003000,0xfffffffc};
        return masks[(trial/3)%8];
    }
    U Count() { std::printf(" C"); return trial%19 ? 8:0; }
    U Node(U processor) {
        std::printf(" N%u",processor);
        return (processor+trial)%4;
    }
    bool Mask(U node,std::uint64_t& mask) {
        std::printf(" B%u",node);
        const U groups[]{0x00000003,0x0000fff0,0xffff0000,0x0000000c};
        mask=0xffffffff00000000ull|groups[node];
        return trial%23!=3;
    }
    void Pin(U mask) { std::printf(" A%08x",mask); }
    void Precision(U value,U mask) { std::printf(" F%x/%x",value,mask); }
    void Name(const char* name) { std::printf(" %s",name); }
    void Color(U color) { std::printf(" %08x\n",color); }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Driver d;
        d.trial=i;
        std::printf("%u",i);
        d.Run();
    }
    return 0;
}
} // namespace driverthread
