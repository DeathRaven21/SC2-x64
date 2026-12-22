#include "maui_text.h"
#include "camera.h"
#include "../mauifloattext_fixture.h"
#include <new>

namespace mauitest {
struct Original : TextRoot {
    void Open(Style style) {
        child=Call(0x983d70,{0,P(root),P(root)});
        Check(child && Word(child)==0x138f34c);
        Byte(child+0x156)=bool(style.i&2);
        Byte(child+0x157)=bool(style.i&8);
        RenderText(style,0x18eb568,0x138f34c,0x998660);
        U ref[]{child,0x18eb568};
        Check(Call(0x9995c0,{},{P(ref)})==child);
        Check(Call(0x999610,{child})==child+0xc0);
        geometry.Word(CallSSE(0x997ff0,{Word(child+0x130)}));
        Trace();
    }
    void Trace() {
        for (U off=0x1a8;off<=0x1e0;off+=4) std::printf("%08x ",Word(child+off));
        std::printf("%x %x %x %x ",Word(child+0xf0),Word(child+0xf8),Byte(child+0xeb),Byte(child+0xec));
    }
    void Step(float seconds) {
        Call(0x998430,{0,child},{Bits(seconds)});
        Trace();
        U renderer[2]{};
        if (!Byte(child+0xec)) Call(0x998660,{0,child},{P(renderer),0});
    }
};
void PrepareFloatText() {
    PrepareText();
    Call(0x1086470);
    Call(0xb661b0);
    U type=bvser32::Lookup(0x156a048);
    Check(type==0x18eb568 && Word(type+8)==0x1e4);
    Check(!std::strcmp(reinterpret_cast<char*>(Call(0x998110)),"CMauiFloatText"));
    U local[20]{};
    Check(Call(0x998120,{0,P(local)},{0})==P(local) && local[0]==0x131f4a4);
    local[0]=0;
    Call(0x998180,{0,0,0,0,P(local)});
    Check(local[0]==0x131f4a4);
    Check(Call(0x998030)==type && Call(0x9993a0)==type);
    Call(0x1086510);
    Call(0x1086490);
    Call(0x10864b0);
    for (U fn=0x10864d0;fn<=0x1086500;fn+=16) Call(fn);
    Call(0x1086550);
    Check(Word(0x18eb564)==0x7fc00000);
}
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace mauitest;
    PrepareFloatText();
    {
        TextRoot host;
        host.Run("root={} bare={}");
        host.Build();
        U obj[0x1e4/4]{},value[5]{};
        host.Global(value,"bare");
        U p=P(obj);
        Check(Call(0x9981d0,{P(host.root),P(value),0,0,p})==p);
        host.Release(value);
        Check(Word(p+0x130)==0 && Word(p+0x150)==~0u && Word(p+0x1a8)==0);
        Call(0x998000,{p,0x11223344});
        Call(0x998010,{p,1});
        Call(0x998020,{p,1});
        Check(Word(p+0x150)==0x11223344 && Word(p+0x154)==0x101);
        U renderer[2]{};
        Call(0x998660,{0,p},{P(renderer),0});
        Call(0x983dc0,{0,P(host.root)});
        host.Delete(p);
        host.Delete(P(host.root));
    }
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    alignas(16) U raw[0x1100/4]{};
    U c=P(raw);
    auto& secondary=*new(raw+0x60/4) camera32::Camera;
    auto& eye=*new(raw+0x5e8/4) camera32::Camera;
    Word(c)=0x1393e24;
    std::strcpy(reinterpret_cast<char*>(c+0x5cc),"WorldCamera");
    Word(c+0x5dc)=11;
    Word(c+0x5e0)=15;
    camera32::Point2 pos{2,6},size{900,540};
    Call(0x9b9c50,{0,c},{P(&pos),P(&size)});
    eye.SetOrthographic(160,90,1,512);
    eye.SetLookAt({71,43,89},{64,0,64},{0,1,0});
    U registry=Call(0x9c12a0);
    Word(registry+4)=P(&c);
    Word(registry+8)=Word(registry+12)=P(&c+1);
    int result=FloatCases<Original>(argc,argv);
    Word(registry+4)=Word(registry+8)=Word(registry+12)=0;
    eye.~Camera();
    secondary.~Camera();
    FreeLibrary(dll);
    Check(Call(0x999580)==0x1577e3c);
    Call(0x10b9600);
    FinishText();
    return result;
}
