#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <string>
#include <vector>

namespace rangefilters {
using U=unsigned;
using floats::Print;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"range filters %d\n",line);std::abort(); }
}
struct Values {
    U normal,selected,rollover;
    float inner[2],outer[2];
    U first,helper;
    bool cutout;
    std::vector<U> words;
    explicit Values(floats::Random& random) {
        normal=random.Next();selected=random.Next();rollover=random.Next();
        for (auto& x:inner) x=random.Value();
        for (auto& x:outer) x=random.Value();
        first=random.Next()%128;
        helper=random.Next()%4;
        cutout=random.Next()&1;
        words.resize(random.Next()%11);
        for (auto& x:words) x=random.Next();
    }
};
inline void Report(const std::string& name,U helper,U first,const U* begin,const U* end,
                   const float* data,bool cutout) {
    std::printf("%zu.",name.size());
    for (unsigned char c:name) std::printf("%02x",unsigned(c));
    std::printf(" %u %u %u ",helper,first,unsigned(end-begin));
    for (;begin!=end;++begin) Print(*begin);
    for (int i=0;i<16;++i) Print(data[i]);
    Print(unsigned(cutout));
}

template<class Renderer> int Run(int argc,char** argv) {
    floats::Random random{0x9f1420};
    int count=argc>1?std::atoi(argv[1]):512;
    const std::string names[]{"AllIntel","Radar","Sonar","Maximum","AllMilitary",
                              "WaypointAbility","A long name for a filter",std::string("radar\0a",7),
                              "","a","Z",std::string(4,char(0xbd))};
    for (int i=0;i<count;++i) {
        {
            Renderer renderer(i);
            renderer.Select({});
            for (U j=0;j<12;++j) {
                auto& name=names[(j*5+i)%12];
                renderer.Define(name,Values(random),j&1);
            }
            renderer.Filters();
            renderer.Copies();
            renderer.Select({"Unregistered","radar","Radar","Radar",names[6],""});
            renderer.Define("Radar",Values(random),i&1);
            renderer.Active();
            for (U n:{4,9,3,22,5}) {
                std::vector<std::string> selected;
                for (U j=0;j<n;++j) selected.push_back(names[random.Next()%12]);
                renderer.Select(selected);
                renderer.Insert(random.Next()%n,random.Next()%n);
                renderer.Insert(n+1,random.Next()%n);
                renderer.Active();
            }
            U first=random.Next()%8,last=first+1+random.Next()%(11-first);
            renderer.Erase(first,last);
            renderer.Filters();
            renderer.Select({"AllMilitary","Radar","WaypointAbility","Z","Maximum",""});
            renderer.Active();
            renderer.Release();
        }
        std::puts("");
    }
    Renderer::Limits();
    return 0;
}
} // namespace rangefilters
