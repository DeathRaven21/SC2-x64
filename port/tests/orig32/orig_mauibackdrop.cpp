#include "maui_textures.h"
#include "shape_batch.h"
#include <windows.h>
#include "../mauibackdrop_fixture.h"

namespace mauitest {
using namespace maui32;
static int __stdcall Counter(std::int64_t* out) { *out=now;return 1; }
static int __stdcall Frequency(std::int64_t* out) { *out=frequency;return 1; }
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
        Check(Word(wheel)==0x1391c9c);
        U ref[2]{};
        Check(Call(0x9b0280,{0,wheel},{P(ref)})==P(ref));
        Check(ref[0]==wheel && ref[1]==0x18ec798 && Word(ref[1]+8)==0x1d4);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x9b0320)),"CMauiWheelBackdrop"));
    }
    void Read(U i) {
        Trace(Word(wheel+0x1c0),Word(wheel+0x1c4),Word(wheel+0x1c8),Word(wheel+0x1cc),Word(wheel+0x1d0));
        if (i%37==0) {
            logging=true;
            Call(0x9b04c0,{0,wheel});
            logging=false;
        }
    }
    void Draw() {
        Call(0x9b0540,{0,wheel},{P(&batch),1});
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
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    script32::Runtime runtime;
    maui32::PrepareTextures();
    for (U fn:{0x9809c0,0x10859a0,0x10859c0,0x10859e0}) Call(fn);
    for (U fn=0x1085a00;fn<=0x1085b40;fn+=16) Call(fn);
    for (U fn:{0x1087060,0x1087080,0x10870a0}) Call(fn);
    for (U fn=0x10870c0;fn<=0x1087120;fn+=16) Call(fn);
    Call(0xb661b0);
    shapes::InitShapes();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0x43a9d0,reinterpret_cast<void*>(BindTexture));
    U temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18ec798);
    Check(Call(0x9b0330,{0,P(temp)},{0})==P(temp));
    int status=Cases<Original>(argc,argv);
    Call(0x10b9b90);
    Call(0x10b9320);
    maui32::FinishTextures();
    return status;
}
