#include "vector_length.h"
#include "vector_unwind.h"
#include "../lineedges_fixture.h"

namespace lineedges {
static U edges[26]{},keys[27]{};
struct Original {
    U v[4]{};
    Original() { for (U i=1;i<=26;++i) keys[i]=P(edges+i-1); }
    Original(const Original& src) {
        Check(Call(0xa2c7d0,{},{P(v),P(src.v)})==P(v));
        Check(!v[1] || v[1]!=src.v[1]);
    }
    ~Original() {
        Call(0xa2c8e0,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    U Size() const { return (v[2]-v[1])/4; }
    U At(U i) const { return v[1]+4*i; }
    U Source(U i,bool alias) const { return alias?At(i):P(keys+i); }
    void Append(U source,bool alias) { Call(0xa2a410,{Source(source,alias),0,0,0,P(v)}); }
    void Insert(U at,U source,bool alias,bool direct) {
        U src=Source(source,alias),out=0;
        if (direct) Call(0xa2c910,{src},{P(v),At(at)});
        else {
            Check(Call(0xa2b330,{0,0,0,0,0,P(v)},{P(&out),At(at),src})==P(&out));
            Check(out==At(at));
        }
    }
    static void Trace(U edge) { Show(edge?(edge-P(edges))/4+1:0); }
    void Trace() const {
        std::printf(" %u/%u:",Size(),(v[3]-v[1])/4);
        for (U i=0;i<Size();++i) Trace(vector32::Read(At(i)));
    }
    void CopyWords(U n) const {
        U out[40]{};
        Check(Call(0xa30900,{n,v[1]},{P(out),P(out+n)})==P(out+n));
        for (U i=0;i<n;++i) Trace(out[i]);
        Check(!out[n]);
    }
    static void Limits() {
        vector32::Cleanup(0xa2c7d0,{0xa2c879});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xa2dae0);
        Check(vector32::captured);
    }
};
} // namespace lineedges
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return lineedges::Run<lineedges::Original>(argc,argv);
}