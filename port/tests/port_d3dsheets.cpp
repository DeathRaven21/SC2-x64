#include "d3dsheets_probe.h"

namespace sheets {
static std::unique_ptr<CD3DVertexFormat> format;
static std::unique_ptr<CD3DVertexStream> borrowed;
static CD3DIndexSheet* indices;
static CD3DVertexSheet* vertices;
static void Begin(U type,U usage,U n,U loan) {
    format = std::make_unique<CD3DVertexFormat>(type);
    Trace('s',format->Type(),format->GetStreamCount());
    for (U i=0; i<numStreams; ++i) Trace('t',format->GetStride(i));
    ID3DVertexStream* streams[MaxStreams]{};
    if (loan<MaxStreams) {
        borrowed = std::make_unique<CD3DVertexStream>(&device,n+10,strides[loan],!usage);
        Check(borrowed->Create());
        streams[loan]=borrowed.get();
    }
    indices = new CD3DIndexSheet(&device,n,usage);
    vertices = new CD3DVertexSheet(&device,format.get(),n,usage,loan<MaxStreams ? streams : nullptr);
    Trace('g',indices->GetDevice()==&device,vertices->GetDevice()==&device,
          vertices->GetFormat()==format.get(),vertices->GetStream(loan)==borrowed.get());
    if (n) Trace('c',vertices->IsStatic());
}
static void CheckIndices(U first,U size,bool a,bool b) {
    Trace('x',indices->GetUsage(),indices->GetCount(),Id(indices->GetBuffer()));
    bool mapped = indices->Lock(first,size,a,b)!=nullptr;
    Trace('m',mapped);
    indices->Unlock();
    indices->Bind();
    indices->Unbind();
}
static void CheckVertices(U first,U size,bool a,bool b) {
    U count=vertices->GetStreamCount();
    Trace('y',vertices->GetUsage(),vertices->GetCount(),count,
          vertices->GetStream(count)==nullptr,vertices->GetStream(~0u)==nullptr);
    for (U i=0; i<count; ++i) {
        auto* stream=vertices->GetStream(i);
        U id=Id(stream->GetBuffer());
        Trace('b',i,id);
        if (id) {
            bool mapped = stream->Lock(first,size,a,b)!=nullptr;
            Trace('m',mapped);
        }
        stream->Unlock();
    }
    vertices->Bind();
    vertices->Unbind();
}
static void Resize(U n) {
    bool ir=indices->Resize(n);
    bool vr=vertices->Resize(n);
    Trace('r',ir,vr,indices->GetCount(),vertices->GetCount());
}
static void Lose() {
    indices->Reset();
    vertices->Reset();
    Check(!indices->Lock(0,1));
    indices->Unlock();
}
static void Restore(bool fail) {
    failNext=fail;
    bool ir=indices->Create();
    failNext=fail;
    bool vr=vertices->Create();
    failNext=false;
    Trace('R',ir,vr);
}
static void End() {
    indices->Release();
    vertices->Release();
    if (borrowed) Trace('B',Id(borrowed->GetBuffer()));
    borrowed.reset();
    format.reset();
    Check(!live);
}
} // namespace sheets
#include "d3dsheets_script.inc"
int main(int argc,char** argv) { return sheets::Run(argc>1 ? std::atoi(argv[1]) : 4096); }
