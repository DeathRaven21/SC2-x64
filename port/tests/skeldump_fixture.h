#pragma once
#include "scm_fixture.h"

namespace skeldump {
using scmtest::U;
using scmtest::Check;
using scmtest::file;
constexpr const char* name="ANI_DumpSkeleton";
inline void Message(const char* s) { std::printf(" c<%s>",s); }
inline void Log(const char* s) { std::printf(" l<%s>",s); }

// Arbitrary key order also covers duplicates, nonempty copies and partial
// erasures which are unusual when printing one well-formed hierarchy.
template<class T> void TreeCase(U i,T& tree) {
    U r=0x8badf00dU^i;
    auto random=[&] { r=r*1664525+1013904223;return r>>12; };
    const U n=i%61;
    for (U j=0;j<n;++j) {
        U parent=j%2?0:random()%19;
        U child=random()%29;
        tree.Add(parent,child);
    }
    tree.Copy(random(),random());
    tree.Trim(random(),random());
}

struct Plan {
    U active,expired,poses;
    explicit Plan(U i) : active(1+(i*19)%7),expired(0),poses(7) {
        switch (i%17) {
        case 0:active=0;break;
        case 1:active=8;break;
        case 2:expired=active;break;
        case 3:poses=0;break;
        case 4:active=7;poses=6;break;
        case 5:active=15;expired=1;poses=2;break;
        case 6:active=15;expired=3;poses=4;break;
        }
        scmtest::Generate(i);
        auto* raw=file.data();
        const U offset=scmtest::Get(raw+8),n=scmtest::Get(raw+44);
        for (U j=1;j<n;++j) {
            auto* parent=raw+offset+j*108+96;
            if (i%5==1) scmtest::Put(parent,j-1);      // far beyond column 50
            if (i%5==2) scmtest::Put(parent,0);
            if (i%5==3 && (j&1)) scmtest::Put(parent,~0u);
        }
    }
};

template<class Runner> int Run(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):512;
    Runner h;
    for (U i=0;i<n;++i) {
        scmtest::trial=i;
        Plan p(i);
        std::printf("%u",i);
        h.Test(p);
        h.Trees(i);
        std::puts("");
    }
    return 0;
}
} // namespace skeldump
