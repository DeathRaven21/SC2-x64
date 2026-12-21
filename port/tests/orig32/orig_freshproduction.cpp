#include "fresh_play.h"

namespace freshproduction {
static U Submit(U send,U,U builder,U,U product,const Plan& d) {
    U ids[10]{},output[3]{};
    Call(0x402ec0,{0,P(ids+2)});
    Call(0x404650,{0,0,0,0,Word(builder+0x198),P(output)},{P(ids+2)});
    cmd32::Command order(9);
    order.values[0]=d.order;order.values[20]=product;
    Call(0x7f1480,{0,send},{P(ids),P(&order),1,0});
    Call(0x402df0,{0,P(ids+2)});
    return Word(builder+0x75c);
}
} // namespace freshproduction

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace freshproduction;
    Prepare();
    Cases(argc,argv,[](const Plan& d) {
        Test(d,Submit);
        Verify(!taskcounts32::Count(0x4f5660) && watch32::Empty());
    });
    FinishSpawn();
}
