#include "vector_length.h"
#include "vector_unwind.h"
#include "../graphbuckets_fixture.h"

namespace graphbuckets {
struct Original {
    struct Ops { U assign,insert,release,cleanup,overflow; };
    static constexpr Ops ops[]{
        {0xa2d1e0,0xa2e8e0,0xa2d2b0,0xa2ea3e,0xa2e050},
        {0xa2ddf0,0xa2ec30,0xa2cfb0,0xa2ed8e,0xa2de40},
        {0xa2e280,0xa2ef30,0xa2d520,0xa2f08e,0xa2e2d0},
        {0xca4080,0xca43a0,0xca30c0,0xca44d2,0xca40d0}
    };
    Ops f;
    U keys[26]{},v[4]{};
    explicit Original(U variant) : f(ops[variant]) {
        for (U i=0;i<26;++i) keys[i]=P(keys+i);
    }
    bool Sites() const { return f.assign==0xca4080; }
    ~Original() {
        if (Sites()) {
            Call(f.release,{0,0,0,0,P(v)});
            Check(!v[1] && !v[2] && !v[3]);
        } else if (v[1]) Call(f.release,{v[1]});
    }
    U Size() const { return (v[2]-v[1])/4; }
    U Capacity() const { return (v[3]-v[1])/4; }
    U At(U i) const { return v[1]+4*i; }
    void Set(U i,U key) { *reinterpret_cast<U*>(At(i))=keys[key]; }
    void Assign(U n,U source,bool alias) {
        U value=alias?At(source):P(keys+source);
        if (Sites()) Call(f.assign,{value,0,0,0,P(v)},{n});
        else Call(f.assign,{value,0,P(v)},{n});
    }
    void Insert(U at,U n,U source,bool alias) {
        U value=alias?At(source):P(keys+source);
        if (Sites()) Call(f.insert,{0,n},{P(v),At(at),value});
        else Call(f.insert,{0,n,P(v)},{At(at),value});
    }
    void Trace() const {
        for (U i=0;i<Size();++i) Show((vector32::Read(At(i))-P(keys))/4);
    }
    // These catch records have a zero adjective word. The command graph
    // variants use 0x40. Both release the new storage and then rethrow.
    static void SiteCleanup(U function,std::initializer_list<U> targets) {
        using vector32::Read;
        auto info=Read(Read(function+6)+1);
        Check(Read(info)==0x19930522 && Read(info+12)==targets.size());
        auto block=Read(info+16);
        for (auto address:targets) {
            auto record=Read(block+16);
            Check(Read(block+12)==1 && !Read(record) && !Read(record+4) && !Read(record+8));
            Check(Read(record+12)==address);
            block+=20;
        }
    }
    static void Limits() {
        for (auto op:ops) {
            if (op.insert==0xca43a0) {
                SiteCleanup(op.insert,{op.cleanup,op.cleanup+12});
                SiteCleanup(0xca4ba0,{0xca4c00});
                SiteCleanup(0xca4cd0,{0xca4d32});
                Check(vector32::Read(0xca44d7)+0xca44db==0xbbc8a0);
                Check(vector32::Read(0xca44e3)+0xca44e7==0xf0dc2a);
                Check(vector32::Read(0xca4c05)+0xca4c09==0xf0dc2a);
                Check(vector32::Read(0xca4d37)+0xca4d3b==0xf0dc2a);
                HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
            } else {
                vector32::Cleanup(op.insert,{op.cleanup,op.cleanup+12});
                HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
            }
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
