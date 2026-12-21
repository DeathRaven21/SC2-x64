#include "textureowner_fixture.h"

static void Formats(U x) {
    U f[]{TextureFormat9(x),NativeFormat9(x),TextureFormat10(x),NativeFormat10(x)};
    floats::Print(f);
}
static void Dump(const TextureContext& c) {
    U options[]{c.type,c.usage,c.format,c.levels,c.skipLevels,c.width,c.height,c.option50};
    Fields(c.source,c.name.c_str(),c.bytes.mData.use_count(),c.bytes.mBegin ? c.bytes.Size() : 0,options);
}
static void Apply(const char* name,U type,U format,U level,bool worker,bool lock) {
    auto bytes=gpg::CopyMemBuffer(data,sizeof data);
    TextureContext c(name,bytes,format,32,64);
    c.type=type;
    c.levels=level;
    auto resources=std::make_shared<DeviceResources9>();
    auto p=std::make_unique<TextureD3D9>(resources,nullptr,c,reinterpret_cast<IDirect3DBaseTexture9*>(&t9));
    Dump(p->GetContext());
    Check(p->Native() && bool(p->SurfaceTexture())==(type==1) &&
          bool(p->CubeTexture())==(type==2) && bool(p->VolumeTexture())==(type==3));
    if (type==1 && lock) p->Lock(level,{},2);
    if (worker) std::thread([&] { p.reset(); }).join();
    else p.reset();
    std::putchar('|');
    resources->DrainTextures();
    Dump(c);
    {
        TextureD3D10 t(nullptr,c,&t10,&view);
        Dump(t.GetContext());
        std::printf("[%d%d]",t.Native()!=nullptr,t.View()!=nullptr);
        floats::Print(t.RequestedFormat());
    }
    Dump(c);
}
#include "textureowner_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 10); }
