#include "navigation_agent.h"
#include "../navtrees_fixture.h"

namespace navtrees {
using namespace nav32;
struct Original {
    U data[6]{0,1},map=P(data);
    bool obstacle;
    explicit Original(bool o):obstacle(o) {
        if (o) Call(0xb4f250,{map});
        else Call(0xb4fe80,{0,0,0,0,map});
    }
    void Insert(U key,U value) {
        U result[2]{},entry[]{key,value,key&65535};
        Call(obstacle?0xb4f340:0xb4ec50,{map},{P(result),P(entry),P(entry+1)});
    }
    void Find(U key,bool erase) {
        U result=0;
        Call(obstacle?0xb4f2b0:0xb4ebc0,{0,0,0,0,map,P(&key)},{P(&result)});
        Out(result!=data[2]);
        if (result==data[2]) return;
        Out(Read(result));
        if (erase) {
            U after=0;
            Call(obstacle?0xb4f2d0:0xb4ebe0,{P(&result),0,0,0,P(&after)},{map});
            Out(after==data[2]?0:Read(after));
        }
    }
    void Edges() {
        Out(data[0]);
        U first=0,head=data[2];
        Call(obstacle?0xb4f290:0xb4ebb0,{P(&first),map});
        if (obstacle) {
            U end=0;
            Call(0xb4f2a0,{P(&end),map});
            if (end!=head || (Call(0xb4f280,{0,map})&255)!=!data[0]) std::abort();
        }
        if (first==head) return;
        U root=Read(head+16);
        if (first!=Call(obstacle?0xb52240:0xb51e20,{root})) std::abort();
        Out(Read(first));Out(Read(Call(obstacle?0xb52220:0xb51e00,{root})));
    }
    void Clear() { Call(obstacle?0xb4f2f0:0xb4ec00,{map}); }
    void Finish(bool alternate) {
        Call(obstacle?0xb4f270:alternate?0xb4eba0:0xb4fee0,{0,0,0,0,map});
        if (data[2]) std::abort();
        Out(data[0]);
    }
};
} // namespace navtrees
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    return navtrees::Run<navtrees::Original>(argc,argv);
}
