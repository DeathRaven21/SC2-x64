#include "vector_length.h"
#include "../uievectors_fixture.h"

namespace eventtest {
struct Original {
    using List=stats32::Vector<U>;
    stats32::Vector<List> q{};
    List sample{};
    static void Append(List& v,U at,U tag) {
        Call(0xa4f1b0,{P(&tag)},{P(&v),P(v.begin)+4*at});
    }
    void Begin(U cap,U n) {
        Check(Call(0xa4e950,{cap,0,0,0,0,P(&q)})&255);
        for (U j=0;j<n;++j) Append(sample,j,j%3);
        List block[2]{};
        Call(0xa4fda0,{0,2},{P(block),P(&sample),0,0});
        Check(P(block[0].end)-P(block[0].begin)==4*n);
        Check(P(block[1].end)-P(block[1].begin)==4*n);
        Call(0xa4ed80,{0,P(block+2)},{P(block)});
        for (auto& v:block) Check(!v.begin && !v.end && !v.cap);
        for (U f:{0xa4fea0u,0xa50250u}) {
            List copy{};
            Call(f,{0,P(&sample),P(&sample)},{P(&copy)});
            Check(P(copy.end)-P(copy.begin)==4*n);
            Check(copy.end==copy.cap);
            for (U j=0;j<n;++j) Check(copy.begin[j]==j%3);
            Call(f==0xa4fea0?0xa4f180:0xa4fef0,{0,0,0,0,P(&copy)});
            Check(!copy.begin && !copy.end && !copy.cap);
        }
    }
    U Size(U j) const { auto& v=q.begin[j];return (P(v.end)-P(v.begin))/4; }
    void Assign(U a,U b) {
        Check(Call(0xa4ff20,{},{P(q.begin+a),P(q.begin+b)})==P(q.begin+a));
    }
    void Add(U j,U at,U tag) { Append(q.begin[j],at,tag); }
    void Resize(U n) {
        List copy{};
        Check(Call(0xa4f450,{},{P(&copy),P(&sample)})==P(&copy));
        Call(0xa4e8d0,{0,P(&q)},{n,0,P(copy.begin),P(copy.end),P(copy.cap)});
    }
    void Insert(U at,U n,U j) {
        auto* value=j<(P(q.end)-P(q.begin))/16?q.begin+j:&sample;
        Call(0xa4eda0,{},{P(&q),P(q.begin)+16*at,n,P(value)});
    }
    void Erase(U a,U b) {
        U next=0;
        Check(Call(0xa4ed40,{0,0,0,0,0,P(&q)},{P(&next),P(q.begin+a),P(q.begin+b)})==P(&next));
        Check(next==P(q.begin+a));
    }
    void Trace() const {
        std::printf("%u[",(P(q.cap)-P(q.begin))/16);
        for (auto* v=q.begin;v!=q.end;++v) {
            std::printf("%u:",(P(v->cap)-P(v->begin))/4);
            for (auto* it=v->begin;it!=v->end;++it) std::putchar('0'+*it);
            std::putchar(',');
        }
        std::putchar(']');
    }
    ~Original() {
        Call(0xa4e4d0,{0,0,0,0,P(&q)});
        Call(0xa4ea20,{0,0,0,0,P(&sample)});
        Check(!q.begin && !q.end && !q.cap && !sample.begin && !sample.end && !sample.cap);
    }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        for (U f:{0xa4f060u,0xa4f530u}) {
            vector32::captured=false;
            Call(f);
            Check(vector32::captured);
            std::puts(vector32::expectedMessage);
        }
    }
};
} // namespace eventtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return eventtest::Run<eventtest::Original>(argc,argv);
}