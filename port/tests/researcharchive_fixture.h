#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace researcharchive {
using U=std::uint32_t;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x ",n); }
struct Sample {
    U index;
    U Mode() const { return index%10; }
    U Size() const { return Mode()<6 ? index/10%8:1; }
    U Seed(U i) const { return 0x1234567u+i*2971+index*880301; }
    U Id(U i) const { return index+31+i*7777; }
    U Listeners(U i) const { return i ? 0:index/10%4; }
    bool Released() const { return Mode()==5; }
    bool Live() const { return Mode()>=6 && (index&16); }
};

inline constexpr const char* table="current={1,2,'command'} current[4]=current";
inline constexpr const char* nameHolder=
    "__serialize_name_for_object={[current._c_object]='holder'} "
    "__serialize_object_for_name={holder=current._c_object}";
inline constexpr const char* checkTable=
    "assert(loaded[4]==loaded and loaded[3]=='command' and "
    "loaded._c_object==__serialize_object_for_name.holder)";

inline void CheckText(const std::string& text,std::uintptr_t p) {
    if (!p) { Require(text=="NULL"); return; }
    const std::string prefix="[CResearchCommand at 0x";
    Require(!text.compare(0,prefix.size(),prefix) && text.back()==']');
    Require(std::strtoull(text.c_str()+prefix.size(),nullptr,16)==p);
}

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
} // namespace researcharchive
