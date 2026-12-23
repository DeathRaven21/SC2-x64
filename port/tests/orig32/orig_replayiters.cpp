#include "bvser.h"
#include "../replayiters_fixture.h"

namespace replayiters {
struct Original {
    void Test(U size,U left,U right,U word) {
        U data[64][7]{};
        U vector[]{0,P(data),P(data+size),P(data+64)};
        U end=0,begin=0;
        Call(0xc8c230,{P(&end),P(vector)});
        Call(0xc8c240,{P(&begin),P(vector)});
        Check(begin==P(data) && end==P(data+size));
        std::printf(" %u",(end-begin)/28);
        for (U fn:{0xc8c250,0xc8c260,0xc8c2a0}) {
            U it=end;
            Call(fn,{P(&it)});
            Check(!it);
        }
        U a=0,b=0;
        Call(0xc8c290,{P(&a)},{P(data+left+1)});
        Call(0xc8c2c0,{P(&b)},{P(data+right+1)});
        auto last=Call(0xc8c280,{P(&a)});
        Check(last==P(data+left) && a==last+28);
        Call(0xc8c270,{P(&a)});
        Call(0xc8c2b0,{P(&b)});
        Check(a==last && b==P(data+right));
        U copy=0;
        Call(0xc8c300,{P(&copy),P(&a)});
        Check(copy==a);
        std::printf(" %u %u",(last-begin)/28,(b-begin)/28);
        for (U fn:{0xc8c2d0,0xc8c2e0,0xc8c2f0})
            std::printf(" %u",Call(fn,{P(&copy),0,P(&b)})&255);
        U pair[]{word^0xffffffffu,0};
        Call(0xc8c310,{P(pair),word});
        Check(pair[0]==~word && pair[1]==word);
        std::printf(" %08x",Call(0xc8c320,{P(pair)}));
    }
};
} // namespace replayiters
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return replayiters::Run<replayiters::Original>(argc,argv);
}
