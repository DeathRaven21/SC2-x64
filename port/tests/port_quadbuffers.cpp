#include "cd3d_probe.h"
#include "../src/moho/QuadBuffers.h"
#include "../src/moho/TextureVertex.h"
using Point=gpg::Vector3;
#include "quadbuffers_fixture.h"

using namespace quadfixture;
using namespace Moho;
struct Format final : ID3DVertexFormat {
    U GetStreamCount() const override { return 2; }
    U uvStride=8;
    U GetStride(U i) const override { return i ? uvStride : 12; }
    void Bind() override { std::abort(); }
};
struct Stream final : ID3DVertexStream {
    U id;
    explicit Stream(U n):id(n) {}
    ~Stream() override { if (id==1) Trace('D',id); }
    std::shared_ptr<gpg::gal::VertexBuffer> GetBuffer() const override { return {}; }
    void* Lock(U first,U count,bool a,bool b) override {
        if (id==1 && count!=maxQuads*4) std::abort();
        return quadfixture::Lock(id,first,count,a,b);
    }
    void Unlock() override { quadfixture::Unlock(id); }
};
struct Sheet final : ID3DVertexSheet {
    mutable Stream stream{3};
    ~Sheet() override { Trace('D',4); }
    ID3DVertexStream* GetStream(U i) const override { Trace('G',i); return &stream; }
    U GetCount() const override { std::abort(); }
    void Bind() override { Trace('b',4); }
    void Unbind() override { Trace('u',4); }
};
struct Index final : ID3DIndexSheet {
    ~Index() override { Trace('D',2); }
    U GetCount() const override { Trace('C'); return maxQuads*6; }
    void* Lock(U first,U count,bool a,bool b) override { return quadfixture::Lock(2,first,count,a,b); }
    void Unlock() override { quadfixture::Unlock(2); }
    void Bind() override { Trace('b',2); }
    void Unbind() override { Trace('u',2); }
};
struct Resources final : ID3DDeviceResources {
    Format format;
    ID3DVertexStream* coordinates=nullptr;
    ID3DVertexFormat* GetVertexFormat(U i) override { Trace('F',i); return &format; }
    ID3DVertexStream* CreateVertexStream(U usage,U slot,U count,ID3DVertexFormat* f) override {
        if (f!=&format) std::abort();
        Trace('S',usage,slot,count);
        return coordinates=new Stream(1);
    }
    ID3DVertexSheet* CreateVertexSheet(U usage,U count,ID3DVertexFormat* f,
                                       ID3DVertexStream* const* bindings) override {
        if (f!=&format || bindings[0] || !coordinates || bindings[1]!=coordinates) std::abort();
        Trace('V',usage,count);
        return new Sheet;
    }
    ID3DIndexSheet* CreateIndexSheet(U usage,U count) override {
        Trace('I',usage,count);
        return new Index;
    }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,Moho::ResourceWatcher*,bool) override { std::abort(); }
};
static Resources resources;
struct Owner : QuadBuffers {
    void Reset() { ResetIndices(); }
};
struct Batch : QuadBatch {
    explicit Batch(Owner& o):QuadBatch(o) {}
    void Init(U n) { if (!Initialize(resources,n)) std::abort(); }
    void LockBuffer() { if (!Lock()) std::abort(); }
    void UnlockBuffer() { Unlock(); }
    void Draw(U n) { if (Count()<n || !QuadBatch::Draw(device_test::device,n)) std::abort(); }
};
static void Setup() { device_test::Initialize(); }
static void Finish() { device_test::Finish(); }
static void Pair(float x,float y) {
    auto p=TextureVertex({0,0,0},0,{x,y}).texCoord;
    floats::Print(p.u);
    floats::Print(p.v);
}
#include "quadbuffers_script.inc"
int main(int argc,char** argv) {
    QuadBuffers invalid;
    resources.format.uvStride=4;
    if (invalid.Coordinates(resources,resources.format) || resources.coordinates) return 3;
    resources.format.uvStride=8;
    return Exercise(argc>1?std::atoi(argv[1]):500);
}
