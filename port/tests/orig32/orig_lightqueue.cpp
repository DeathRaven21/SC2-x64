#include "vector_unwind.h"
#include "vector_length.h"
#include "../lightqueue_fixture.h"

namespace lightqueue {
struct Original {
    stats32::Vector<Light> lists[2]{};
    ~Original() {
        for (auto& list:lists) if (list.begin) Call(0xbbc8a0,{},{P(list.begin)});
    }
    void Copy(U sequence,U count) {
        Light input[11]{};
        for (U i=0;i<count;++i) input[i]=Source(sequence,i);
        stats32::Vector<Light> src{0,input,input+count,input+11},dst{};
        Check(Call(0x8880d0,{},{P(&dst),P(&src)})==P(&dst));
        Check(P(dst.end)-P(dst.begin)==count*60 && dst.end==dst.cap);
        for (auto p=dst.begin;p!=dst.end;++p) Show(*p);
        Call(0x76c470,{0,0,0,0,P(&dst)});
        Check(!dst.begin && !dst.end && !dst.cap);
    }
    void Begin(U k,U room) {
        if (room) Check(Call(0x68bdb0,{0,0,0,0,room,P(lists+k)})&255);
    }
    void Push(U k,Light v) { Call(0x68cac0,{P(lists+k)},{P(&v)}); }
    void Assign(U to,U from) {
        U p=P(lists+to);
        Check(Call(0x680bc0,{},{p,P(lists+from)})==p);
    }
    void Insert(U at,U source,Light v) {
        auto& list=lists[0];
        U from=source==(P(list.end)-P(list.begin))/60?P(&v):P(list.begin+source);
        U out=0;
        Check(Call(0x68ca50,{0,0,0,0,0,P(&list)},{P(&out),P(list.begin)+60*at,from})==P(&out));
        Check(out==P(list.begin+at));
        Out(list.begin[at].id);
    }
    void Clear(U k) {
        auto& list=lists[k];
        auto* data=list.begin;
        auto* end=list.cap;
        Call(0x682470,{0,0,0,0,P(&list)});
        Check(list.begin==data && list.end==data && list.cap==end);
    }
    void Dump(U k) {
        auto& list=lists[k];
        Out((P(list.end)-P(list.begin))/60);
        for (auto p=list.begin;p!=list.end;++p) Show(*p);
    }
};
} // namespace lightqueue
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    vector32::Cleanup(0x8880d0,{0x888191});
    vector32::Cleanup(0x68c790,{0x68c93d,0x68c949});
    int rc=lightqueue::Run<lightqueue::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x68c1b0);
    lightqueue::Check(vector32::captured);
    return rc;
}
