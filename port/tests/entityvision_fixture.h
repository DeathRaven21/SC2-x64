#pragma once
#include "vision_fixture.h"

namespace entityvision {
using visiontest::U;
using visiontest::Check;
using floats::Print;

struct Sample {
    U index;
    U id,focus;
    bool fog,unit,hidden;
    explicit Sample(U i)
        // 0xaab398. Use unit IDs for cases that call the unit ticker.
        // Props carry the 0x200 mask and cannot appear in a 0x100 query.
        : index(i),id((i&32 ? 0u:0x20000000u)|(i&1 ? 0x10u:0x0ff00010u)),
          focus((i>>1)%4==3 ? ~0u : (i>>1)%4),fog(!(i&8)),unit(i&32),hidden(i&64) {}
};

struct Step {
    float from[3],to[3];
    bool fog,present,built;
    U values[8];
    Step(const Sample& s,U k,floats::Random& rnd) {
        for (U i=0;i<3;++i) {
            from[i]=float(rnd.Next()%2048)*.125f;
            to[i]=float(rnd.Next()%2048)*.125f;
        }
        built=(s.index+k)%5==2;
        present=((s.index+k)%7)!=3;
        fog=((s.index+k)%5)>0;
        for (auto& word:values) word=rnd.Next();
        const U radius=(k==2 || ((s.index+k)%4)==0) ? 0 : rnd.Next()%40+1;
        values[0]=radius|((s.index+k)&1u ? 0x80000000u : 0);
        if (k==5) values[0]=0xffffffffu;
    }
};

template<class Node> void Record(const Node* node) {
    Print(U(bool(node)));
    if (node) {
        Print(U(node->allied));Print(node->from);Print(node->to);
    }
}

template<class State> int Run(int argc,char** argv) {
    floats::Random rng{0x21a5c652};
    const U count=argc>1 ? U(std::strtoul(argv[1],nullptr,10)) : 1024;
    for (U i=0;i<count;++i) {
        Sample test(i);
        State view(test);
        for (U k=0;k<8;++k) view.Receive(Step(test,k,rng));
        view.Close(test);
        std::putchar('\n');
    }
    return 0;
}
} // namespace entityvision
