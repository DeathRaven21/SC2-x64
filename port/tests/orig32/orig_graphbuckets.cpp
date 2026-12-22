#include "vector_length.h"
#include "vector_unwind.h"
#include "../graphbuckets_fixture.h"

namespace graphbuckets {
struct Original {
    struct Ops { U assign,insert,release,cleanup,overflow; };
    static constexpr Ops ops[]{
        {0xa2d1e0,0xa2e8e0,0xa2d2b0,0xa2ea3e,0xa2e050},
        {0xa2ddf0,0xa2ec30,0xa2cfb0,0xa2ed8e,0xa2de40},
        {0xa2e280,0xa2ef30,0xa2d520,0xa2f08e,0xa2e2d0}
    };
    Ops f;
    U keys[26]{},v[4]{};
    explicit Original(U variant) : f(ops[variant]) {
        for (U i=0;i<26;++i) keys[i]=P(keys+i);
    }
    ~Original() { if (v[1]) Call(f.release,{v[1]}); }
    U Size() const { return (v[2]-v[1])/4; }
    U Capacity() const { return (v[3]-v[1])/4; }
    U At(U i) const { return v[1]+4*i; }
    void Set(U i,U key) { *reinterpret_cast<U*>(At(i))=keys[key]; }
    void Assign(U n,U source,bool alias) {
        Call(f.assign,{alias?At(source):P(keys+source),0,P(v)},{n});
    }
    void Insert(U at,U n,U source,bool alias) {
        Call(f.insert,{0,n,P(v)},{At(at),alias?At(source):P(keys+source)});
    }
    void Trace() const {
        for (U i=0;i<Size();++i) Show((vector32::Read(At(i))-P(keys))/4);
    }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        for (auto op:ops) {
            vector32::Cleanup(op.insert,{op.cleanup,op.cleanup+12});
            vector32::captured=false;
            Call(op.overflow);
            Check(vector32::captured);
        }
    }
};
} // namespace graphbuckets
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return graphbuckets::Run<graphbuckets::Original>(argc,argv);
}