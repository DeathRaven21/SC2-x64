#include "unit_runtime.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../entityposequeue_fixture.h"

namespace posequeue {
using namespace bvser32;

struct Original {
    unit32::Entity actor;
    U sim[0xb70/4]{},poses[3]{},counts[3][3]{};
    U e=actor.Obj();
    Original() {
        Redirect();
        for (auto& c:counts) c[1]=c[2]=1;
        Word(e+0x1a4)=P(sim);
        Call(0x609c40,{e+0x108});
        vector32::Cleanup(0x76b8b0,{0x76ba5c,0x76bb24});
        Insertions();
    }
    void Insertions() {
        U queue[4]{};
        for (U n=0;n<47;++n) {
            U i=(n*7)%3,pos=(n%4==0) ? n:(n*5)%(n+1);
            U item[]{n+1,n%5 ? P(poses+i):0,n%5 ? P(counts[i]):0};
            U src=n%7==1 ? queue[1]+12*(n/2):P(item),out=0;
            Check(Call(0x76bc00,{0,0,0,0,0,P(queue)},{P(&out),queue[1]+12*pos,src})==P(&out));
            Check(out==queue[1]+12*pos && queue[2]==queue[1]+12*(n+1));
            std::printf("%u",(queue[3]-queue[1])/12);
            for (auto& c:counts) std::printf(".%u",c[1]);
            for (U p=queue[1];p<queue[2];p+=12) std::printf(" %u",Word(p));
            std::puts("");
        }
        Call(0x76b480,{0,queue[2]},{queue[1]});
        Call(0xbbc8a0,{},{queue[1]});
        for (auto& c:counts) Check(c[1]==1);
    }
    ~Original() {
        Call(0x612780,{0,0,0,0,e+0x108});
        Call(0x8aefd0,{},{Word(e+0x248)});
        for (U p=sim[0xa3c/4];p!=sim[0xa40/4];p+=12) Call(0x76bd20,{p});
        if (sim[0xa3c/4]) Call(0xbbc8a0,{},{sim[0xa3c/4]});
        for (auto& c:counts) Check(c[1]==1);
    }
    void Add(const Record& r) { Call(0x760f50,{},{e,P(&r)}); }
    void Remove(U index) {
        Call(0x761360,{},{e,index});
        if (!Word(e+0x248)) Check(Word(e+0x108)==Word(e+0x10c));
    }
    void Tick(U tick) {
        sim[0x920/4]=tick;
        auto result=Call(0x760290,{0,e+0x34});
        Check(Word(e+0x1d0)==tick);
        U s=Word(e+0x248);
        Check(s && Word(s)==e);
        std::printf("%d %u\n",int(result),(Word(s+12)-Word(s+8))/44);
        Trace(reinterpret_cast<const void*>(Word(e+0x108)),Word(e+0x10c)-Word(e+0x108));
    }
    void Pose(U id,U index) {
        U p[3]{id,P(poses+index),P(counts[index])};
        Call(0x76bd10,{P(p),P(sim)});
        U last=sim[0xa40/4]-12;
        Check(!std::memcmp(p,reinterpret_cast<void*>(last),12));
        U cap=(sim[0xa44/4]-sim[0xa3c/4])/12;
        std::printf("%u %u %u %u\n",id,(sim[0xa40/4]-sim[0xa3c/4])/12,counts[index][1],cap);
    }
};
} // namespace posequeue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    int rc=posequeue::Cases<posequeue::Original>(argc>1 ? std::atoi(argv[1]) : 512);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x76b250);
    if (!vector32::captured) std::abort();
    return rc;
}
