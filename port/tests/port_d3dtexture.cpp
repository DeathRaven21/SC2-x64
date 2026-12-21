#include "cd3d_probe.h"
#include "../src/moho/D3DTextureSheet.h"
#include "gpg/Stream.h"
#include "d3dtexture_fixture.h"

namespace texture_test {
namespace gal=gpg::gal;
using Moho::CD3DDynamicTextureSheet;

struct Texture : gal::Texture {
    U id;
    Texture(const gal::TextureContext& c,U i) : gal::Texture(c),id(i) {
        context_.width ^= 8;
        context_.option50=option;
    }
    gal::TextureLock Lock(U level,const gpg::Rect2i& r,U flags) override {
        auto result=Map(id,level,{r.x0,r.y0,r.x1,r.y1},flags);
        return {flags,level,result.pitch,result.pixels};
    }
    bool Unlock(U level) override { return Unmap(id,level); }
    void ToDDS(gpg::MemBuffer<char>& out) const override {
        Trace('d',id);
        out={{},payload,payload+length};
    }
    void Bind(U) override { std::abort(); }
};
static std::weak_ptr<Texture> last;
struct Backend : device_test::RendererProbe {
    std::shared_ptr<gal::Texture> CreateTexture(const gal::TextureContext& c) override {
        auto id=Created(c.source,c.type,c.usage,c.format,c.levels,c.skipLevels,c.width,c.height,
                        c.option50,c.bytes.mBegin,U(c.bytes.Size()));
        if (!id) return {};
        auto t=std::make_shared<Texture>(c,id);
        last=t;
        return t;
    }
};
struct Stream : gpg::Stream {
    IO io;
    explicit Stream(U n) {
        mReadPos=mWritePos=mReadStart=mWriteStart=io.data;
        mReadEnd=mWriteEnd=io.data+n;
    }
    unsigned VirtRead(char* p,U n) override { return io.Read(mReadPos,p,n); }
    bool VirtWrite(const char* p,U n) override { return io.Write(mWritePos,p,n); }
};
static std::unique_ptr<CD3DDynamicTextureSheet> sheet;
static void Start() {
    gal::DeviceContext c(gal::DeviceContext::D3D9);
    gal::Device::Create<Backend,Backend>(c);
}
static void Stop() { gal::Device::Destroy(); }
static void Recreate() { bool ok=sheet->Create(); Trace('c',ok); }
static void Begin(U w,U h,U f,U usage,bool alt) {
    sheet=std::make_unique<CD3DDynamicTextureSheet>(&device_test::device,w,h,f,usage,alt);
    Trace('s',sheet->GetDevice()==&device_test::device,sheet->Alternate());
    Recreate();
}
static void Inspect(const Box& b) {
    auto pair=sheet->GetDimensions();
    auto texture=sheet->GetTexture();
    Trace('g',pair.first,pair.second,sheet->IsReady(),bool(texture));
    if (texture) {
        floats::Print(sheet->GetSize());
        Trace('o',sheet->GetOption50(),texture.use_count());
    }
    U pitch=0xeaeaeaea;
    void* dest=payload;
    bool mapped=sheet->Lock(pitch,dest);
    Observe(mapped,pitch,dest);
    if (mapped) { bool ok=sheet->Unlock(); Trace('u',ok); }
    dest=payload;
    pitch=0x77777777;
    mapped=sheet->LockRegion({b.left,b.top,b.right,b.bottom},pitch,dest);
    Observe(mapped,pitch,dest);
    if (mapped) { bool ok=sheet->Unlock(); Trace('u',ok); }
}
static void Read(U available) {
    Stream stream(available);
    stream.io.Fill();
    bool ok=sheet->Read(stream);
    stream.io.Result(ok,stream.mReadPos);
}
static void Write(U available,bool prefix,bool fail) {
    Stream stream(available);
    stream.io.denyWrite=fail;
    bool ok=sheet->Write(stream,prefix);
    stream.io.Result(ok,stream.mWritePos);
}
static void Transfer(U available) {
    Stream stream(available);
    stream.WriteBlock(payload,length);
    char data[260]{};
    stream.ReadBlock(data,length);
    Dump(data,length);
    Stream words(available);
    U value{};
    Check(words.WriteUInt32(option));
    Check(words.ReadUInt32(value));
    Trace('w',value,U(words.mWritePos-words.mWriteStart),U(words.mReadPos-words.mReadStart));
    Stream copy(available);
    copy.io.Fill();
    Trace('b',copy.ReadBlock(data,length+4));
    Dump(data,length+4);
}
static void Clear() {
    sheet->Reset();
    Check(last.expired());
}
static void End() {
    sheet.reset();
    Check(last.expired());
}
} // namespace texture_test
#include "d3dtexture_script.inc"
int main(int argc,char** argv) { return texture_test::Run(argc>1 ? std::atoi(argv[1]) : 4096); }
