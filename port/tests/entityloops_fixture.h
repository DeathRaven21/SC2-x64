#pragma once
#include "stistrings_fixture.h"

namespace loops {
using namespace stistr;
inline void Number(U n) { std::printf("%u ",n); }
inline void Bytes(const std::string& s) {
    Number(U(s.size()));
    for (unsigned char c:s) std::printf("%02x",unsigned(c));
    std::putchar(' ');
}
inline void Emit(const Map& m) {
    Number(U(m.size()));
    for (const auto& [key,value]:m) { Bytes(key); Bytes(value); }
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):384;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Driver d(i);
        auto entries=Inputs(i);
        std::string key=entries.empty() ? "missing":entries[i%entries.size()].first;
        auto tag=std::string(16+i%7,'L')+std::to_string(i);
        for (auto& k:{std::string(),key,tag,std::string("A"),std::string("a\0c",3)}) d.Lookup(k);
        d.Set(key,"ambient");
        d.Set(tag,"long sound name with punctuation!");
        d.Set(tag,"long sound name with punctuation!");
        d.Set(tag,nullptr);
        d.Set(key,nullptr);
        d.Set(key,nullptr);
        d.Finish(i);
        std::puts("");
    }
    return 0;
}
} // namespace loops
