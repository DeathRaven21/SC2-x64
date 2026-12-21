#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <vector>

namespace armyconstant {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
using Slots=std::array<U,8>;
struct Sample {
    U trial,index,command;
    std::string name,label;
    bool flag;
    Slots indices{};
    explicit Sample(U i) : trial(i),index(0xf00bc123*i),command(i%4==3 ? i*357911u : i%3),
        name(i%34,'a'+i%26),label(i*37%66,'Z'-i%26),flag((i&4)!=0) {
        for (U k=0;k<8;++k) indices[k]=(i>>(2*(k%4)))&3;
    }
};
template<class Driver>
int Cases(unsigned count,const char* path) {
    Driver::Init();
    for (U i=0;i<count;++i) {
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        Driver driver;
        Sample sample(i);
        driver.Save(f,sample);
        long size=std::ftell(f);
        Check(size>64);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        driver.Load(f,sample);
        Check(std::ftell(f)==size);
        std::fclose(f);
        std::putchar('\n');
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace armyconstant
