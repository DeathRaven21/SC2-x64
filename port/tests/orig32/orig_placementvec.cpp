#include "vector_length.h"
#include "../placementvec_fixture.h"

namespace placement {
struct Ref {
    U table,strong,weak,id;
    static void __thiscall Dispose(Ref* r) { Check(!r->strong && r->weak==1);Release(r->id); }
    static void __thiscall Destroy(Ref* r) { Check(!r->strong && !r->weak); }
};
struct Handle { U id; Ref* control; };
struct Original {
    U kind;
    U ops[3]{0,P(reinterpret_cast<void*>(Ref::Dispose)),P(reinterpret_cast<void*>(Ref::Destroy))};
    Handle values[13]{};
    Ref refs[13]{};
    U v[4]{};
    explicit Original(U k):kind(k) {
        for (U j=1;j<13;++j) {
            refs[j]={P(ops),1,1,j};
            values[j]={j,&refs[j]};
        }
    }
    U Slot(U i) const { return v[1]+i*(kind==2?4:8); }
    U Value(U src) const { return src<13?P(values+src):Slot(src-13); }
    void Reserve(U n) { Call(0xa54e20,{0,P(v)},{n}); }
    void Resize(U n,U src) {
        if (src) ++refs[src].strong;
        Call(0xa55160,{0,n,P(v)},{src,P(values[src].control)});
    }
    void Append(U src) {
        if (kind) Call(0xa54f30,{0,Value(src)},{P(v)});
        else Call(0xa54a00,{Value(src)},{P(v)});
    }
    void Insert(U at,U n,U src) {
        if (!kind) Call(0xa55d30,{},{P(v),Slot(at),n,Value(src)});
        else if (kind==1) Call(0xa56700,{0,Value(src)},{P(v),Slot(at)});
        else Call(0xa56110,{n},{P(v),Slot(at),Value(src)});
    }
    void Erase(U first,U last) {
        U it=0;
        if (kind==2) Call(0xa55480,{},{P(v),P(&it),Slot(first),Slot(last)});
        else Call(kind?0xa559d0:0xa55250,{0,0,0,0,0,P(v)},{P(&it),Slot(first),Slot(last)});
        Check(it==Slot(first));
    }
    void Trace(U n) const {
        Check(v[2]==Slot(n));
        std::printf(" %u:",(v[3]-v[1])/(kind==2?4:8));
        for (U j=0;j<n;++j) {
            auto* item=reinterpret_cast<const Handle*>(Slot(j));
            Check(item->id<13);
            if (kind!=2) Check(item->control==values[item->id].control);
            std::printf("%x",item->id);
        }
        if (kind!=2) for (auto& r:refs) std::printf(".%x",r.strong);
    }
    void Finish() {
        if (kind!=2) {
            Handle local[3]{};
            Call(kind?0xa57b80:0xa57a00,{0,P(local),3,0,P(&values[1])},{0,0});
            Check(local[2].id==1 && local[2].control==&refs[1]);
            Call(kind?0xa55a80:0xa55d10,{0,P(local+3)},{P(local)});
            for (auto& r:refs) if (r.id) Call(0x429250,{0,P(&r)});
        }
        Call(kind==2?0xa54aa0:kind?0xa54de0:0xa54980,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
        if (kind!=2) for (auto& r:refs) Check(!r.strong && !r.weak);
    }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        for (U f:{0xa56020u,0xa55b10u,0xa56300u}) {
            vector32::captured=false;
            Call(f);
            Check(vector32::captured);
            std::puts(vector32::expectedMessage);
        }
    }
};
} // namespace placement
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return placement::Cases<placement::Original>(argc,argv);
}