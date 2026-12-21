#pragma once
#include "float_fixture.h"

namespace retirement {
using U=std::uint32_t;
using floats::Bits;
using floats::Print;
#define Check(ok) do { if (!(ok)) { std::fprintf(stderr,"entityretire line %d: %s\n",__LINE__,#ok);std::abort(); } } while (false)

constexpr const char* Init=R"(
events = ''
function make(tag)
    return {
        tag=tag,
        OnDestroy=function(self) events=events..'D'..self.tag end,
        OnAttachedDestroyed=function(self,child) events=events..'A'..self.tag..child.tag end,
        OnParentDestroyed=function(self,parent) events=events..'P'..self.tag..parent.tag end,
    }
end
)";
template<class T> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    T world;
    for (U i=0;i<n;++i) {
        world.Begin(i);
        for (U j=0;j<4;++j) world.Create(j,i);
        world.Join(1,0,i);
        world.Join(2,0,i);
        world.Join(3,1,i);
        world.Join(0,3,i);      // cycle
        world.Join(1,2,i);      // already attached
        world.Separate(3,0);    // wrong parent
        if (i&1) {
            world.Separate(1,0);
            world.Join(1,2,i);
        }
        for (U j=0;j<4;++j) world.Show(j);
        for (U j=0;j<4;++j) {
            U index=(i/2+((i&8)?3:1)*j)%4;
            world.Destroy(index);
            if (i&(16u<<j)) world.Update();
        }
        world.Update();
        // Exercise spare capacity, aliased input and backward copies in the removal list.
        world.InsertLight(i^0x80000000u,0,0);
        world.InsertLight(i*491u,i,1+i%7);
        world.InsertLight(~i,i/2,0);
        world.End();
    }
    world.Shutdown();
    return 0;
}
} // namespace retirement