#include "vision.h"

namespace visiontest {
void Original::Grow() {
    Output out;
    Circle circles[7]{};
    for (unsigned i=0;i<7;++i) circles[i].radius=float(i);
    auto insert=[&](unsigned offset,unsigned first,unsigned last) {
        Call(0xa1c530,{P(&out)},{P(out.begin+offset),P(circles+first),P(circles+last)});
        out.Dump();
    };
    insert(0,0,4);
    insert(2,4,5);
    insert(1,5,6);
    insert(5,2,4);
}
} // namespace visiontest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    visiontest::U pool[7]{};
    Call(0xa1b850,{},{P(pool)});
    Call(0xa1b8b0,{0,P(pool)},{0});
    // Check the pool's standalone node-pointer list helpers independently of
    // the inlined copies in the allocator and destructor.
    using namespace visiontest;
    U a=5,b=7,list[3]{0,Call(0xa1c480),0};
    Call(0xa1c340,{P(&a)},{P(list)});
    Call(0xa1c340,{P(&b)},{P(list)});
    Check(Call(0xa1c300,{P(list)})==2);
    const U head=*reinterpret_cast<U*>(list[1]);
    Check(*reinterpret_cast<U*>(head+8)==5);
    Call(0xa1c310,{0,0,0,0,P(list)});
    Check(Call(0xa1c300,{P(list)})==1);
    Call(0xa1c2c0,{P(list)});
    Check(list[1]==0 && list[2]==0);
    Cases<Original>(argc,argv);
}
