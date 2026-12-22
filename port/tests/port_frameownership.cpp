#include <gpg/DListNode.h>
#include <memory>
#include "frameownership_fixture.h"

namespace frameownership {
template<class T> struct CountFree {
    using value_type=T;
    Trace* log;
    explicit CountFree(Trace& trace) : log(&trace) {}
    template<class V> CountFree(const CountFree<V>& other) : log(other.log) {}
    T* allocate(std::size_t n) { return std::allocator<T>{}.allocate(n); }
    void deallocate(T* p,std::size_t n) {
        ++log->freed;
        std::allocator<T>{}.deallocate(p,n);
    }
};
using Shared=std::shared_ptr<U>;
struct Dispose {
    Trace* log;
    void operator()(U*) const { ++log->disposed; }
};
static Shared Make(Trace& log,U* ptr,bool owned) {
    if (!owned) return Shared(Shared{},ptr);
    return Shared(ptr,Dispose{&log},CountFree<U>(log));
}
struct Native {
    static void Compare(U a,U b,U) { std::printf("%u",unsigned(a==b)); }
    static void Owners(U i,U) {
        U x,y;
        Trace a,b;
        Shared target=Make(b,i&16 ? nullptr:&y,!(i&32));
        Shared source=i&64 ? Shared(target,i&4 ? nullptr:&x):Make(a,i&4 ? nullptr:&x,!(i&8));
        std::weak_ptr<U> wa,wb;
        if ((i&1) && !(i&64)) wa=source;
        if (i&2) wb=target;
        Shared copy=source;
        if (i&128) source=Shared(source,&i);
        auto trace=[&] {
            U ca=0,cb=0;
            for (auto* p:{&copy,&source,&target}) {
                if (auto* d=std::get_deleter<Dispose>(*p))
                    (d->log==&a ? ca:cb)=U(p->use_count());
            }
            a.Print(ca);
            b.Print(cb);
        };
        trace();
        auto& src=i&256 ? target:source;
        target=src;
        trace();
        for (auto* p:{&copy,&source,&target}) {
            p->reset();
            trace();
        }
    }
    static void Unlink(U n,U index,U) {
        gpg::DListNode ring[8];
        for (U j=1;j<n;++j) ring[j].MoveToTailOf(ring);
        for (int pass=0;pass<2;++pass) {
            ring[index%n].Unlink();
            for (U j=0;j<n;++j)
                std::printf("%u%u",U(ring[j].mPrev-ring),U(ring[j].mNext-ring));
        }
    }
};
} // namespace frameownership
int main(int argc,char** argv) {
    return frameownership::Cases<frameownership::Native>(argc,argv);
}
