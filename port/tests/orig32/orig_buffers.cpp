#include "../buffers_fixture.h"
#include "queues9.h"
static U dev10[0x13c/4]{0x13a79b4};
static void Count() {
    floats::Print(queues9::At(0x18ca7a0));
    floats::Print(queues9::At(0x18ca7a4));
}
struct Buffer {
    U ptr=0, control=0;
    U Slot(U n) const { return reinterpret_cast<U*>(queues9::At(ptr))[n]; }
    void Make(U* dev,U fn,const void* ctx) {
        Check(Call(fn,{0,P(dev)},{P(this),P(ctx)})==P(this));
        Check(ptr && control && queues9::At(control+4)==1);
    }
    void Drop() { Call(0xb99aa0,{P(this)}); }
    void Exercise(U offset,U size,U flags,bool valid,bool vertex,U field) const {
        Regs self{0,ptr};
        U ctx=Call(Slot(1),self);
        if (vertex) {
            Check(!(Call(Slot(4),self)&255));
            auto* c=reinterpret_cast<U*>(ctx);
            VertexBufferContext v(c[1],c[3],c[4],c[2]);
            v.flag=c[5]&255;
            Context(v);
        } else {
            auto* c=reinterpret_cast<U*>(ctx);
            IndexBufferContext i(c[2]);
            i.format=c[1]; i.usage=c[3]; i.flag=c[4]&255;
            Context(i);
        }
        if (!valid) return;
        Offset(reinterpret_cast<void*>(Call(Slot(2),self,{offset,size,flags})));
        Offset(reinterpret_cast<void*>(queues9::At(ptr+field+4)));
        Check(queues9::At(ptr+field)&255);
        Call(Slot(3),self);
        Check(!(queues9::At(ptr+field)&255) && !queues9::At(ptr+field+4));
    }
};
static void Apply(IndexBufferContext a,VertexBufferContext b,U offset,U size,U flags,bool worker) {
    using namespace queues9;
    Buffer ia,va,ib,vb;
    ia.Make(dev,0xb9c820,&a);
    va.Make(dev,0xb9c740,&b);
    ib.Make(dev10,0xbb1410,&a);
    vb.Make(dev10,0xbb12f0,&b);
    Count();
    Check(Call(0xba8a30,{ia.ptr})==((fail&1) ? 0 : P(&i9)));
    Check(Call(0xbacc40,{va.ptr})==((fail&2) ? 0 : P(&v9)));
    Check(Call(0xbb74b0,{ib.ptr})==((fail&4) ? 0 : P(b10)));
    Check(Call(0xbb89b0,{vb.ptr})==((fail&16) ? 0 : P(b10+2)));
    ia.Exercise(offset,size,flags,!(fail&1),false,0x1c);
    va.Exercise(offset,size,flags,!(fail&2),true,0x20);
    ib.Exercise(offset,size,flags,!(fail&12),false,0x24);
    vb.Exercise(offset,size,flags,!(fail&48),true,0x28);
    if (worker) Thread(2);
    va.Drop();
    ia.Drop();
    Thread(1);
    Count();
    ib.Drop();
    vb.Drop();
    std::putchar('|');
    Call(0xba86f0);
    Call(0xbac900);
    a.flag=b.flag=true;
    U rawI[0x24/4]{},rawV[0x28/4]{};
    Call(0xba87c0,{0,0,0,0,0,P(&a)},{P(rawI),P(std::malloc(16))});
    Call(0xbac9d0,{0,0,0,0,0,P(&b)},{P(rawV),P(std::malloc(16))});
    Count();
    Buffer{P(rawI)}.Exercise(0,0,0,false,false,0);
    Buffer{P(rawV)}.Exercise(0,0,0,false,true,0);
    Call(0xbaca70,{0,P(rawV)});
    Call(0xba8860,{0,P(rawI)});
    Count();
}
#include "../buffers_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    queues9::Init(&d9);
    dev10[0xd4/4]=P(&d10);
    int result=Run(argc>1 ? std::atoi(argv[1]) : 100);
    queues9::Finish();
    return result;
}
