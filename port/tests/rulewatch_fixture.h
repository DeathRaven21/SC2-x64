#pragma once
#include "float_fixture.h"
#include <string>

namespace rulewatch {
using U=std::uint32_t;
inline U time;
inline std::string Map(const char* path) {
    if (*path=='x') return {};
    if (*path=='A' || *path=='a') return "/units/test.bp";
    return std::string("/blueprints/subdirectory/")+path;
}
constexpr const char* init="log='' __active_mods={} __blueprints={} "
    "function ReloadBlueprint(s) log=log..s..';' end";
inline void Require(bool b) { if (!b) std::abort(); }
inline void Pending(float deadline,const char* name,U count) {
    std::printf("%08x/%s/%u ",floats::Bits(deadline),name,count);
}
template<class Driver> int Run(int n) {
    floats::Random rng{0x5b5390};
    const char* files[]={"a.bp","b.bp","A-alias.BP","x.bp","c.bp","other.dds","d.bp"};
    for (int i=0;i<n;++i) {
        Driver d;
        time=(i%9)*1000;
        d.Event("A.bp",1);
        d.Event("gone.bp",2);
        d.Event("b.bp",3);
        d.Event("x.bp",4);
        d.Step(0);
        time+=249;
        d.Event("a.bp",3);
        d.Step(1);
        time+=250;
        d.Step(0);
        ++time;
        d.Step(0);
        time+=250;
        d.Step(1);
        for (int j=0;j<10;++j) {
            unsigned messages=rng.Next()%5;
            for (U k=0;k<messages;++k) {
                auto* file=files[rng.Next()%std::size(files)];
                d.Event(file,1+rng.Next()%5);
            }
            time+=rng.Next()%430;
            d.Step(j%2);
        }
        time+=501;
        d.Step(1);
        d.Finish();
    }
    return 0;
}
} // namespace rulewatch
