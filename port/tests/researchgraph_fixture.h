#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace researchgraph {
using U=std::uint32_t;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf("%x ",x); }
inline constexpr const char* table="data={1,2,'task'} data[4]=data";
inline constexpr const char* checkTable=
    "assert(loaded[1]==1 and loaded[3]=='task' and loaded[4]==loaded)";
struct Sample {
    U index;
    U Mode() const { return index%10; }
    U Count() const { return Active()?1+index/10%6:index/10%7; }
    bool Active() const { return Mode()>=7; }
    bool Legacy() const { return Mode()==6; }
    bool HasThread() const { return Legacy() || Active(); }
    U Value(U j) const { return 0xf1020c03u+index*14924+j*93; }
    std::string Name() const { return std::string(index%34+1,char('A'+index%26)); }
    bool Waiting() const { return index&2; }
    bool DbFirst() const { return !(index&1); }
};
template<class Driver> int Cases(U count,const char* path) {
    Driver::Register();
    FILE* f=std::fopen(path,"w+b");
    Require(f);
    for (U i=0;i<count;++i) {
        Driver d;
        Sample sample{i};
        std::rewind(f);
        d.Write(f,sample);
        const auto size=std::ftell(f);
        Require(size>0);
        std::rewind(f);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(f));
        std::putchar(' ');
        std::rewind(f);
        d.Read(f,sample);
        Require(std::ftell(f)==size);
        std::putchar('\n');
    }
    std::fclose(f);
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace researchgraph
