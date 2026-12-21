#include "buffers_fixture.h"

static void Count() {
    floats::Print(IndexBufferD3D9::AllocatedBytes());
    floats::Print(VertexBufferD3D9::AllocatedBytes());
}
template<class B> static void Exercise(B& b,U offset,U size,U flags,bool valid) {
    Context(b.GetContext());
    if (!valid) return;
    Offset(b.Lock(offset,size,flags));
    Offset(b.Mapping());
    Check(b.Locked());
    b.Unlock();
    Check(!b.Locked() && !b.Mapping());
}

static void Apply(const IndexBufferContext& a,const VertexBufferContext& b,U offset,U size,U flags,bool worker) {
    auto resources=std::make_shared<DeviceResources9>();
    auto ia=std::make_shared<IndexBufferD3D9>(resources,&d9,a);
    auto va=std::make_shared<VertexBufferD3D9>(resources,&d9,b);
    auto ib=std::make_shared<IndexBufferD3D10>(&d10,a);
    auto vb=std::make_shared<VertexBufferD3D10>(&d10,b);
    Count();
    Check(ia->Native()==((fail&1) ? nullptr : &i9));
    Check(va->Native()==((fail&2) ? nullptr : &v9));
    Check(ib->Native()==((fail&4) ? nullptr : b10));
    Check(vb->Native()==((fail&16) ? nullptr : b10+2));
    Check(!va->QueryFlag() && !vb->QueryFlag());
    Exercise(*ia,offset,size,flags,!(fail&1));
    Exercise(*va,offset,size,flags,!(fail&2));
    Exercise(*ib,offset,size,flags,!(fail&12));
    Exercise(*vb,offset,size,flags,!(fail&48));
    auto drop=[&] { va.reset(); ia.reset(); };
    if (worker) std::thread(drop).join();
    else drop();
    Count();
    ib.reset();
    vb.reset();
    std::putchar('|');
    resources->Drain();
    {
        IndexBufferD3D9 rawI(a,std::make_unique<unsigned char[]>(16));
        VertexBufferD3D9 rawV(b,std::make_unique<unsigned char[]>(16));
        Count();
        Context(rawI.GetContext());
        Context(rawV.GetContext());
    }
    Count();
}
#include "buffers_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 100); }
