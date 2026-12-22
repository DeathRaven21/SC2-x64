#pragma once
#include <cstdio>
#include <cstdlib>
namespace wldowners {
using U=unsigned;
inline void Require(bool ok) { if (!ok) std::abort(); }
template<class Backend> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    Backend world;
    for (int i=0;i<count;++i) {
        U mask=(U(i)*13u)&15;
        world.Begin();
        std::printf("%u ",mask);
        world.Rules(mask&1);
        world.Map(mask&2);
        world.Task(mask&4,mask&8);
        world.Unlink(U(i)%6,(U(i)/6)%6);
        world.End();
    }
    return 0;
}
} // namespace wldowners
