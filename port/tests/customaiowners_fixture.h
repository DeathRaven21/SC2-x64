#pragma once
#include "customaioptions_fixture.h"
#include <algorithm>

namespace customaiowners {
using customaioptions::U;
using customaioptions::Check;
using customaioptions::Text;
using customaioptions::Item;

struct Trial {
    U i;
    bool Preset() const { return (i/4)%2; }
    U Kind() const { return i%4; }
    U Data() const { return 0xf8b34d27u+i; }
    U Number() const { return i%7==3?0xffafa120u:i*0x1745fad3u; }
    bool HasControls() const { return i%3; }
    std::string Value(U n) const {
        if ((i+n)%3==1) return Item(i+n);
        return "controlled option "+std::to_string(n)+" for "+std::to_string(i);
    }
};
inline void State(U kind,bool preset,U data,bool controls) {
    std::printf(" option%u %u %08x %u",kind,U(preset),data,U(controls));
}
inline void Word(U value) { std::printf(" %08x",value); }
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0xc3c4e0};
    for (U i=0;i<count;++i) {
        Trial trial{i};
        std::printf("%u",i);
        Probe p(trial);
        p.Show();
        U size=i%23;
        for (U j=0;j<size;++j) {
            U key=j%5?random.Next()%16-4:random.Next();
            if (j%3) p.Assign(key,trial.Value(j));
            else p.Insert(key,trial.Value(j),random.Next());
            p.Get(key);
        }
        p.Get(random.Next());
        p.Dump();
        p.Copy();
        p.Erase(random.Next(),random.Next());
        p.Dump();
        std::puts("");
    }
    Probe::Limits();
    return 0;
}
} // namespace customaiowners