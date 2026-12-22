#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace rulepreload {
using U=unsigned;
#define Require(ok) do { if (!(ok)) {std::fprintf(stderr,"%s +%d\n",__FILE__,__LINE__); std::abort();} } while(false)
inline std::string Mods(bool modded,U i) {
    // Embedded zeros make the string length distinct from strlen.
    const U sizes[][4]={{0,1,3,4},{5,6,15,32}};
    return std::string(sizes[modded][i%4],'\0');
}
template<class Driver> int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]):32;
    for (int i=0;i<count;++i) {
        Driver d;
        bool first=i&1;
        auto a=Mods(first,U(i)/2),b=Mods(!first,U(i)/2);
        auto select=[&](const std::string& mods) {
            U state=d.Resolve(mods);
            std::printf("%u ",state);
            return state;
        };
        Require(!select(a) && !select(b));
        d.Queue();
        if (i&2) d.Queue(); // Replace the two pending workers.
        if (i&4) {
            d.Resume(i&8);
            d.Resume(!(i&8));
        }
        if (i&16) d.Unload(first); // A deleter must finish the pending loader.
        Require(select(a)==((i&16) ? 0u:1u+first));
        Require(select(b)==1u+!first);
        if (i&16) {
            d.Queue();
            Require(select(a)==1u+first);
        }
        Require(d.Resolve(a)==1u+first && d.Resolve(b)==1u+!first);
        d.Queue(); // Neither live owner should be replaced.
        d.Unload(first);
        d.Unload(!first);
        if (i&8) d.Unload(first); // Releasing an empty slot is valid.
        Require(!select(b) && !select(a));
        d.Queue();
        if (!(i&4)) d.Resume(i&8);
        Require(select(a)==1u+first && select(b)==1u+!first);
        Require(d.Loads()==4+U(bool(i&16)));
        std::printf("%u\n",d.Loads());
        // Leave two completed worker owners or two entirely pending ones.
        d.FinalQueue(i);
    }
    return 0;
}
} // namespace rulepreload
