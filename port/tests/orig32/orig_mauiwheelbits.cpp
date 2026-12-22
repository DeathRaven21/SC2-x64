#include "maui_textures.h"
#include "shape_batch.h"
#include <windows.h>
#include <cstddef>
#include "../mauiwheelbits_fixture.h"

namespace mauitest {
using namespace maui32;
struct Sheet {
    U counts[3]{0,1,1};
    U sheetVT[6]{},sheet=P(sheetVT),texVT[2]{},texture=P(texVT),context[20]{};
    static U __thiscall Context(void* self) {
        auto* item=reinterpret_cast<Sheet*>(P(self)-offsetof(Sheet,texture));
        return P(item->context);
    }
    static U __thiscall Texture(void* self,U* out) {
        auto* item=reinterpret_cast<Sheet*>(P(self)-offsetof(Sheet,sheet));
        std::printf(" get");
        out[0]=P(&item->texture);
        out[1]=0;
        return P(out);
    }
    Sheet(U width,U height) {
        sheetVT[5]=P(reinterpret_cast<void*>(Texture));
        texVT[1]=P(reinterpret_cast<void*>(Context));
        context[18]=width;
        context[19]=height;
    }
};
static Sheet first{128,96},second{101,511};
static U __thiscall LoadSheet(void*,U* out,const char* path,U watcher,U fallback) {
    auto& item=Load(path,watcher,fallback&255)?second:first;
    ++item.counts[1];
    out[0]=P(&item.sheet);
    out[1]=P(item.counts);
    return P(out);
}
static U __thiscall Resources(void*) {
    static U vt[11],table=P(vt);
    vt[10]=P(reinterpret_cast<void*>(LoadSheet));
    return P(&table);
}
static U __cdecl Device() {
    static U vt[15],table=P(vt);
    vt[14]=P(reinterpret_cast<void*>(Resources));
    return P(&table);
}
static bool logging;
static void __cdecl Log(const char* fmt,...) {
    if (!logging) return;
    char text[384];
    va_list ap;
    va_start(ap,fmt);
    std::vsnprintf(text,sizeof(text),fmt,ap);
    va_end(ap);
    std::printf(" {%s}",text);
}
struct Original : TextureState {
    shapes::Session batch;
    U wheel=0;
    void Start() {
        wheel=FirstChild();
        Check(Word(wheel)==0x1391f14);
        U ref[2]{};
        Check(Call(0x9b16d0,{0,wheel},{P(ref)})==P(ref));
        Check(ref[0]==wheel && ref[1]==0x18ec8f8 && Word(ref[1]+8)==0x204);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x9b1770)),"CMauiWheelBits"));
    }
    void Read(U i) {
        auto* v=reinterpret_cast<U*>(wheel);
        U l=v[0x1c4/4],p=v[0x1e0/4],q=v[0x1f0/4],sheet=v[0x1fc/4];
        Check(first.counts[1]==1u+(sheet==P(&first.sheet)));
        Check(second.counts[1]==1u+(sheet==P(&second.sheet)));
        Trace(v[0x1d4/4],v[0x1d8/4],sheet==P(&first.sheet)?1:sheet?2:0,
              (v[0x1c8/4]-l)/28,(v[0x1cc/4]-l)/28,(v[0x1e4/4]-p)/32,(v[0x1e8/4]-p)/32,
              (v[0x1f4/4]-q)/2,(v[0x1f8/4]-q)/2,reinterpret_cast<void*>(l),
              reinterpret_cast<void*>(p),reinterpret_cast<std::uint16_t*>(q));
        if (i%37==0) {
            logging=true;
            Call(0x9b1a10,{0,wheel});
            logging=false;
        }
    }
    void Add() {
        U n=(Word(wheel+0x1c8)-Word(wheel+0x1c4))/28;
        for (U j=0;j<n;++j) Call(0x9b1a30,{j},{wheel});
    }
    void Wrap() {
        U* v=reinterpret_cast<U*>(wheel);
        auto size=[&] { return (v[0x1e4/4]-v[0x1e0/4])/32; };
        while (size()<=(16384*4)) Call(0x9b1a30,{0},{wheel});
        U q=v[0x1f0/4];
        Wrapped(size(),(v[0x1f4/4]-q)/2,reinterpret_cast<std::uint16_t*>(q));
    }
    void Draw() {
        Call(0x9b2220,{0,wheel},{P(&batch),1});
        batch.Flush();
    }
    void End() {
        Call(0x983dc0,{0,root});
        Check(Byte(wheel+0xec));
        Delete(wheel,true);
        Check(first.counts[1]==1 && second.counts[1]==1);
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    using namespace mauitest;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    script32::Runtime runtime;
    maui32::PrepareTextures();
    for (U fn:{0x9809c0,0x10859a0,0x10859c0,0x10859e0}) Call(fn);
    for (U fn=0x1085a00;fn<=0x1085b40;fn+=16) Call(fn);
    for (U fn:{0x1087140,0x1087160,0x1087180}) Call(fn);
    for (U fn=0x10871a0;fn<=0x1087200;fn+=16) Call(fn);
    Call(0xb661b0);
    shapes::InitShapes();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    U temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18ec8f8);
    Check(Call(0x9b1780,{0,P(temp)},{0})==P(temp));
    int status=Cases<Original>(argc,argv);
    Call(0x10b9bf0);
    Call(0x10b9320);
    maui32::FinishTextures();
    return status;
}
