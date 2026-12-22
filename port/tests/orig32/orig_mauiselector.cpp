#include "maui_textures.h"
#include "shape_batch.h"
#include <windows.h>
#include "../mauiselector_fixture.h"

namespace mauitest {
using namespace maui32;
static void __stdcall BindTexture(U* ref) {
    Check(ref[0]!=0);
    Bound(Word(ref[0]+12),Word(ref[0]+16));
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
        Check(Word(wheel)==0x1392494);
        U ref[2]{};
        Check(Call(0x9b44a0,{0,wheel},{P(ref)})==P(ref));
        Check(ref[0]==wheel && ref[1]==0x18eca10 && Word(ref[1]+8)==0x214);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x9b4560)),"CMauiWheelSelector"));
    }
    void Read(U i) {
        auto* w=reinterpret_cast<U*>(wheel);
        Trace(w[0x1d0/4],Byte(wheel+0x1dc),w[0x1e0/4],w[0x1e4/4],w[0x1e8/4],w[0x1ec/4],
              w[0x1f0/4],Byte(wheel+0x1f4),w[0x1f8/4],w[0x18c/4],Byte(wheel+0xea),Byte(wheel+0xeb));
        if (i%37==0) {
            logging=true;
            Call(0x9b4790,{0,wheel});
            logging=false;
        }
    }
    bool Send(Event e) {
        U m[15]{e.type};
        m[10]=e.axis;
        m[11]=U(std::uint16_t(e.x))|(U(std::uint16_t(e.y))<<16);
        m[12]=U(std::uint16_t(e.a))|(U(std::uint16_t(e.b))<<16);
        return (Call(0x9b4810,{0,wheel},{P(m)})&255)!=0;
    }
    void Frame(float dt) { Call(0x9b5140,{0,wheel},{Bits(dt)}); }
    void Hide(bool value) { Call(0x9b52b0,{0,wheel},{value}); }
    void Position(U n,U total) {
        U p[2]{};
        Check(Call(0x9b4fe0,{total,n,0,0,0,wheel},{P(p)})==P(p));
        std::printf(" pos:%08x,%08x",p[0],p[1]);
    }
    void Draw(U i) {
        Word(wheel+0x104)=Bits(i%3?.35f:0);
        Word(wheel+0x108)=Bits(3);
        Word(wheel+0x10c)=Bits(-4);
        Call(0x9b4c70,{0,wheel},{P(&batch),1});
        batch.Flush();
    }
    void End() {
        Call(0x983dc0,{0,root});
        Check(Byte(wheel+0xec));
        Delete(wheel,true);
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
    for (U fn:{0x1087260,0x1087280,0x10872a0}) Call(fn);
    for (U fn=0x10872c0;fn<=0x1087380;fn+=16) Call(fn);
    Call(0xb661b0);
    shapes::InitShapes();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0x43a9d0,reinterpret_cast<void*>(BindTexture));
    U temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18eca10);
    Check(Call(0x9b4570,{0,P(temp)},{0})==P(temp));
    int status=Cases<Original>(argc,argv);
    Call(0x10b9c80);
    Call(0x10b9320);
    maui32::FinishTextures();
    return status;
}
