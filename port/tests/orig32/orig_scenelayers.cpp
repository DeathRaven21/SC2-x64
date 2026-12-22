#include "bvser.h"
#include "vector_length.h"
#include "../scenelayers_fixture.h"

namespace scenelayers {
static void __fastcall Release(U p,U,U flags) {
    Check(flags==1);
    bvser32::Word(p)=0;
}
struct Original {
    U methods[1]{P(reinterpret_cast<void*>(Release))};
    U widgets[maxSize+1][20]{},scene[5]{},extra[4]{};
    static void Setup() { bvser32::Redirect(); }
    ~Original() {
        if (scene[2]) Call(0xbbc8a0,{},{scene[2]});
        if (extra[1]) Call(0xbbc8a0,{},{extra[1]});
    }
    U Widget(U i) {
        if (i==maxSize) return 0;
        widgets[i][0]=P(methods);
        widgets[i][1]=i;
        return P(widgets[i]);
    }
    void Set(U j,int order) { widgets[j][19]=U(order); }
    void Add(U j) { Call(0xb210f0,{0,0,0,0,0,P(scene)},{Widget(j)}); }
    void Raise(U j) { Call(0xb21160,{0,0,P(scene)},{Widget(j)}); }
    void Remove(U j) {
        Call(0xb211f0,{0,0,0,0,P(scene),Widget(j)});
        Check(!widgets[j][0]);
    }
    void Append(U n) {
        extra[1]=extra[2]=extra[3]=~0u;
        Call(0xb122d0,{P(extra)});
        Check(!extra[1] && !extra[2] && !extra[3]);
        for (U i=0;i<n;++i) {
            U item=Widget(i);
            Call(0xb12330,{P(&item),0,0,0,P(extra)});
        }
        Show(extra);
        extra[2]=extra[1];
    }
    void Reorder(int budget,U seed) {
        for (U p=scene[2];p!=scene[3];p+=4) {
            U n=(extra[2]-extra[1])/4;
            Call(0xb12f60,{p},{P(extra),extra[1]+4*(seed%(n+1))});
        }
        Call(0xb21be0,{},{extra[1],extra[2],U(budget),0});
        Show(extra);
    }
    static void Show(const U* p) {
        Count((p[2]-p[1])/4,(p[3]-p[1])/4);
        for (U item=p[1];item!=p[2];item+=4) Id(bvser32::Word(bvser32::Word(item)+4));
    }
    void Trace() { Show(scene+1); }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0xb13120);
        Check(vector32::captured);
        std::puts(vector32::expectedMessage);
    }
};
} // namespace scenelayers

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return scenelayers::Run<scenelayers::Original>(argc,argv);
}