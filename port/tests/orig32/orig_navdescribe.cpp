#include "navigation_agent.h"
#include "bvser.h"
#include "path_obstacles.h"
#include "../navdescribe_fixture.h"

namespace navdescribe {
using namespace nav32;
std::string discarded;
void __cdecl Release(void* p) {
    // Only this delete receives the final, unprinted source list.
    if (P(__builtin_return_address(0))==0xb4e9af && p)
        discarded=static_cast<const char*>(p);
    std::free(p);
}
void Emit(U& value) {
    Text(reinterpret_cast<const char*>(value));
    std::free(reinterpret_cast<void*>(value));
    value=0;
}
struct Original {
    void Describe(const Trial& d) {
        Agent agent;
        Route paths[2];
        U req[2][2]{},dir[2][8]{},pointers[2]{},text=0;
        for (U k:{0u,1u}) {
            auto& r=paths[k];
            req[k][0]=P(&r.route);req[k][1]=k+1;
            r.owner[0]=P(req[k]);
            dir[k][3]=d.field[k];pointers[k]=P(dir[k]);
            if (d.directionMask&(1u<<k)) r.path[0x6c/4]=P(pointers+k);
            Write(P(r.path)+1,d.requested[k]);
            if (d.handleMask&(1u<<k)) agent.Set(0x78+4*k,P(r.owner));
            for (U j=0;j<d.n[k];++j) r.Add(d.key[k][j],d.cell[k][j]);
            Call(0xb4e880,{0,0,0,0,P(&text),P(req[k])});
            Emit(text);
            discarded.clear();
            Call(0xb4e8f0,{0,P(req[k])},{0,0});
            Text(discarded.empty()?nullptr:discarded.c_str());
        }
        U pending=0;
        Call(0xb41730,{P(&pending),agent.a});
        if (paths[1].owner[2]!=1+(pending!=0)) std::abort();
        Out(pending!=0);Out(pending==agent.Get(0x7c));
        Call(0xb37d90,{0,0,0,0,P(&pending)});
        Out(paths[1].owner[2]==1);
        U weak=0;
        Call(0xb35a10,{P(&weak),agent.a});
        if (paths[0].owner[2]!=1+(weak!=0)) std::abort();
        Out(weak!=0);Out(weak==agent.Get(0x78));
        Call(0xb37d90,{0,0,0,0,P(&weak)});
        Out(weak!=0);Out(paths[0].owner[2]==1);
        Call(0xb373d0,{},{agent.a,P(&text)});
        Emit(text);
        Out(paths[0].owner[2]==1 && paths[0].owner[1]==100);
    }
    void Owners(U i) {
        U map[5]{},node=0;
        Call(0xb4fc90,{P(map)});
        for (U j=0;j<i%68;++j) {
            U key=OwnerKey(i,j),id=1+j;
            Call(0xb4fce0,{P(map)},{P(&node),P(&key),P(&id)});
            Out(Read(node+4));
        }
        U first=0,end=0;
        Call(0xb4fcc0,{P(&first),P(map)});
        Call(0xb4fcd0,{P(&end),P(map)});
        Out(map[0]);Out(first==end?~0u:Read(first));
        node=first;
        while (Call(0xb4fdb0,{P(&node),0,P(&end)})&255) {
            auto p=Call(0xb4fdc0,{P(&node)});
            Out(Read(p));Out(Read(p+4));
            Call(0xb4fdd0,{0,0,P(&node)});
        }
        for (node=Read(end+0x14);node!=end;) {
            Out(Read(node));Out(Read(node+4));
            Call(0xb52be0,{0,0,P(&node)});
        }
        Call(0xb4fcb0,{0,0,0,0,P(map)});
        if (map[0] || map[2]) std::abort();
    }
    void Grids() {
        for (U fn:{0xb37c60u,0xb37d30u}) {
            U owner=Call(0xefe00e,{},{12}),grid=Call(0xefe00e,{},{16});
            Write(owner,grid);Write(owner+4,2);Write(owner+8,1);
            Write(grid,Pack({2,3}));Write(grid+4,6);Write(grid+8,0);
            Write(grid+12,Call(0xefe00e,{},{6}));
            U a=owner,b=owner;
            for (U* h:{&a,&a,&b}) {
                Call(fn,{0,0,0,0,P(h)});
                Out(*h!=0);Out(Read(owner+4));Out(Read(owner)!=0);
            }
            Call(0xb37d90,{0,0,0,0,P(&owner)});
            Out(owner!=0);
        }
    }
};
} // namespace navdescribe

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();bvser32::Redirect();pathstamp32::Prepare();
    HookJump(0xefe003,reinterpret_cast<void*>(navdescribe::Release));
    return navdescribe::Run<navdescribe::Original>(argc,argv);
}
