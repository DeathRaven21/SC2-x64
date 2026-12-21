#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace framesync {
using U=std::uint32_t;
using Checksum=std::array<U,4>;
inline void Show(const Checksum& value) {
    for (U word:value) std::printf("%08x",word);
}

template<class Driver> int Run(int argc,char** argv) {
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):512;
    for (unsigned i=0;i<count;++i) {
        constexpr unsigned periods[]={50,1,2,3,5,25,127,128,129,200};
        unsigned period=periods[i%10];
        unsigned start=i%4==0?0:i%4==1?126:i%4==2?unsigned(-5):period*(i+1)-1;
        Driver driver(period);
        for (unsigned beat=0;beat<128;++beat)
            driver.Set(beat,Checksum{0x99a00000u+i,0x44u,beat,~beat});
        for (unsigned k=0;k<(i%64==0?140u:8u);++k) {
            unsigned beat=start+k;
            std::array<U,21> input{};
            for (unsigned j=0;j<input.size();++j) input[j]=i*7919u+j*541u+beat;
            unsigned size=(k*13u+i*17u)%85u;
            driver.Publish(beat,input.data(),size);
            std::printf("%u %u %u ",i,beat,period);
            Show(driver.Read(beat&127));
            Show(driver.Read((beat+1)&127));
            Show(driver.Pending());
            std::putchar('\n');
        }
    }
    return 0;
}
} // namespace framesync
