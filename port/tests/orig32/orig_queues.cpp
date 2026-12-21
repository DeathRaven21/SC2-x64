#include "../queues_fixture.h"
#include "queues9.h"

static void Apply(const U* actions,int n,int step) {
    using namespace queues9;
    Thread(2);
    for (int i=0;i<n;++i) {
        if (actions[i]==0) {
            auto* t=&indices[i];
            Call(0xba8ab0,{0,P(&t)});
        } else if (actions[i]==1) {
            auto* t=&vertices[i];
            Call(0xbaccc0,{0,P(&t)});
        } else {
            U record[0x58/4]{P(&textures[i])};
            Call(0xb99d30,{0,0,0,0,P(record+1)},{P("queue")});
            Call(0xbabba0,{},{P(record)});
            Call(0xb99e50,{0,P(record+1)});
        }
    }
    Regs self{0,P(dev)};
    std::printf("w%u",Call(0xb9d1a0,self)&255);
    Thread(1);
    std::putchar('|');
    if (step==1) Call(0xba86f0);
    if (step==2) Call(0xbac900);
    if (step==3) Call(0xbaba90);
    std::putchar('|');
    std::printf("m%u",Call(0xb9d1a0,self)&255);
    std::printf("e%u,%u",Call(0xb9d1a0,self)&255,Call(0xbb1e80,self));
}
#include "../queues_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    queues9::Init(&d);
    int result=Run(argc>1 ? std::atoi(argv[1]) : 10);
    queues9::Finish();
    return result;
}
