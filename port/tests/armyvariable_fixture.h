#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>

namespace armyvariable {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U u; std::memcpy(&u,&f,4); return u; }
struct Sample {
    U i;
    int version;
    std::string name;
    explicit Sample(U n) : i(n),version(int(n%6)-1),name(n*17%40,'A'+n%26) {}
    U Value(U k) const { return i*747796405u+k*2891336453u+277803737u; }
    bool Flag(U k) const { return (Value(k)>>(k%29))&1; }
    float Number(U k) const { return float(int(Value(k)))*.00001f; }
    U Count() const { return i%5; }
    bool Signals() const { return i%11==0; }
    static constexpr U signal=0x7f810002,quiet=signal|0x400000;
    template<class Add> void PopulateSets(Add add) const {
        for (U k=0;k<6;++k) for (U j=0;j<(i+k)%5;++j) add(k,Value(k*6+j)%255);
    }
    void Economy(void* output) const {
        auto* dst=static_cast<char*>(output);
        for (U k=0;k<21;++k) {
            U bits=k<6?Value(k):Bits(Number(k));
            if (k==6 && Signals()) bits=signal;
            std::memcpy(dst+4*k,&bits,4);
        }
    }
};

template<class Driver>
int Cases(unsigned count,const char* path) {
    Driver::Init();
    for (U i=0;i<count;++i) {
        Driver driver;
        Sample s(i);
        driver.Populate(s);
        for (int pass=0;pass<2;++pass) {
            FILE* file=std::fopen(path,"w+b");
            Check(file);
            driver.Write(file,s.version,pass==0);
            long size=std::ftell(file);
            Check(size>300);
            std::rewind(file);
            for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
            std::rewind(file);
            if (!pass) {
                driver.Read(file,s.version);
                Check(std::ftell(file)==size);
            }
            std::fclose(file);
            std::putchar('\n');
        }
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace armyvariable
