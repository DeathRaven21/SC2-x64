#include "texfactory_fixture.h"
#include "gpg/Log.h"

class Warnings : public gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        Warning(text.c_str());
    }
};
static void Dump(const TextureContext& c) {
    U options[]{c.type,c.usage,c.format,c.levels,c.skipLevels,c.width,c.height,c.option50};
    Fields(c.source,c.name.c_str(),c.bytes.mBegin ? c.bytes.Size() : 0,options);
}
static void Apply(U source,const char* name,const U* o) {
    TextureContext c(name,gpg::CopyMemBuffer(bytes,sizeof bytes),o[2],o[5],o[6]);
    c.source=source;
    c.type=o[0]; c.usage=o[1]; c.levels=o[3]; c.skipLevels=o[4]; c.option50=o[7];
    {
        auto t=CreateTexture9(std::make_shared<DeviceResources9>(),&d9,c,{Create,Describe,Load,LoadCube,LoadVolume});
        Dump(t->GetContext());
    }
    {
        auto t=CreateTexture10(&d10,c,Load10);
        Dump(t->GetContext());
    }
    Dump(c);
}
#include "texfactory_script.inc"
// CPU uploads use a native D3D9Ex fallback when ordinary D3D9 is
// unavailable. Check its creation flags outside the original trace.
static DWORD seenUsage;
static D3DPOOL seenPool;
static HRESULT WINAPI InspectBlank(IDirect3DDevice9*,UINT,UINT,UINT,DWORD usage,D3DFORMAT,
                                   D3DPOOL pool,IDirect3DTexture9**) {
    seenUsage=usage;
    seenPool=pool;
    return E_FAIL;
}
static void CheckExtendedSheets() {
    TextureContext c{};
    c.source=2; c.format=12; c.width=c.height=1024;
    auto resources=std::make_shared<DeviceResources9>(true);
    auto check=[&](U usage,U levels,DWORD flags,D3DPOOL pool) {
        c.usage=usage; c.levels=levels;
        seenUsage=~DWORD(0);
        auto t=CreateTexture9(resources,&d9,c,{InspectBlank});
        Check(seenUsage==flags && seenPool==pool && t->GetContext().usage==usage);
    };
    check(1,1,D3DUSAGE_DYNAMIC,D3DPOOL_DEFAULT);
    check(1,0,D3DUSAGE_AUTOGENMIPMAP,D3DPOOL_DEFAULT);
    check(1,2,0,D3DPOOL_DEFAULT);
    check(2,1,D3DUSAGE_DYNAMIC,D3DPOOL_DEFAULT);
    check(3,1,0,D3DPOOL_SYSTEMMEM);
}
int main(int argc,char** argv) {
    CheckExtendedSheets();
    Warnings w;
    gpg::GetLogBuffer()->AddTarget(&w);
    int result=Run(argc>1 ? std::atoi(argv[1]) : 10);
    gpg::GetLogBuffer()->RemoveTarget(&w);
    return result;
}
