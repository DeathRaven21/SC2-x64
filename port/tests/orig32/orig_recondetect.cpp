#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../recondetect_fixture.h"

namespace recondetect {
struct Original {
    U proxy=0;
    Request *first,*last,*end;
    Original(U reserve) {
        static_assert(sizeof(Request)==12);
        first=last=reinterpret_cast<Request*>(Call(0x685200,{0,reserve}));
        end=first+reserve;
    }
    void Append(Request r) { Call(0x681e50,{P(this)},{P(&r)}); }
    void Insert(U at,U index) {
        U result=0;
        Check(Call(0x6833f0,{0,0,0,0,0,P(this)},{P(&result),P(first+at),P(first+index)})==P(&result));
        Check(result==P(first+at));
    }
    void Show() {
        auto a=P(this);
        U range[2]{};
        Check(Call(0x685220,{P(range),P(&first)},{P(&last)})==P(range));
        Check(range[0]==P(first) && range[1]==P(last));
        U n=Call(0x681e20,{a});
        Check(n==U(last-first));
        std::printf(" [%u]",n);
        for (U j=0;j<n;++j) {
            auto* p=reinterpret_cast<Request*>(Call(0x681e40,{j,a}));
            Check(p==first+j);
            p->Show();
        }
    }
    ~Original() {
        Call(0x681df0,{0,0,0,0,P(this)});
        Check(!first && !last && !end);
    }
};
} // namespace recondetect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    vector32::Cleanup(0x684ef0,{0x685077,0x685083});
    int rc=recondetect::Run<recondetect::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x685160);
    recondetect::Check(vector32::captured);
    return rc;
}
