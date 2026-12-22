#include "orig32.h"
#include "../uiptrvec_fixture.h"

namespace uiptrvec {
struct Original {
    U **begin,**end,**capacity,**local;
    U* buffer[2]{};
    U trial;
    explicit Original(U i):trial(i) {
        if (i%2) Call(0xa47310,{P(this)});
        else Call(0xa47a80,{P(this),P(buffer)},{2});
        Check(begin==buffer && end==begin && local==begin && capacity==begin+2);
        // Apparent pointer references to a49b10 in the image lie within
        // MOVSS instructions with displacement 0xa4. The body is a RET.
        Check(Call(0xa49b10,{i})==i);
    }
    void Reserve(U n) { Call(0xa472b0,{n,0,P(this)}); }
    void Insert(U at,U** source,U count) {
        Call(0xa47970,{P(this)},{P(begin+at),P(source),P(source+count)});
    }
    void Print() {
        U count=U(end-begin);
        U cap=Call(0xa47960,{0,P(this)});
        Check(cap==U(capacity-begin));
        std::printf(" [%u/%u/%d]",count,cap,begin==local);
        for (U k=0;k<count;++k) {
            Check(Call(0xa47300,{P(this),0,k})==P(begin+k));
            Values::Show(begin[k]);
        }
    }
    void Reset() {
        const U entries[]{0xa47330,0xa47aa0,0xa480c0};
        Call(entries[trial%3],{0,0,0,0,P(this)});
        Check(begin==local && begin==end && capacity==begin+2);
    }
    void Copy(U** source,U count,U add) {
        U* out[48]{};
        Check(Call(0xa480f0,{0,P(source),P(source+count)},{P(out)})==P(out+count));
        U f=trial%2?0xa49a20:0xa49a50;
        Check(Call(f,{P(out+count),P(out+count+add),0,0,0,P(out)})==P(out+add));
        for (U k=0;k<count+add;++k) Values::Show(out[k]);
    }
};
} // namespace uiptrvec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return uiptrvec::Run<uiptrvec::Original>(argc,argv);
}
