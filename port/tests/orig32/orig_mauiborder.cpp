#include "maui_textures.h"
#include "../mauiborder_fixture.h"

namespace mauitest {
using namespace maui32;
static void __cdecl Log(const char* fmt,...) {
    char text[384];
    va_list ap;
    va_start(ap,fmt);
    std::vsnprintf(text,sizeof(text),fmt,ap);
    va_end(ap);
    std::printf(" {%s}",text);
}
static void __stdcall Bind(U* ref) {
    U t=ref[0];
    if (Word(t+12)==2) std::printf(" #%08x",Word(t+32));
    else std::printf(" %s",reinterpret_cast<const char*>(Word(t+64)<16?t+44:Word(t+44)));
}
struct Point { float x,y,z;U color;float u,v; };
static void __stdcall Quad(Point* a,Point* b,Point* c,Point* d) {
    for (auto* v:{a,b,c,d}) Vertex(v->x,v->y,v->z,v->color,v->u,v->v);
}
struct Original : TextureState {
    void Draw(U n,bool dump) {
        U c=FirstChild(),ref[2]{},batch[0x160/4]{};
        Check(Word(c)==0x138ce34);
        Call(0x981270,{0,c},{P(ref)});
        Check(ref[0]==c && ref[1]==0x18ea4b0 && Word(ref[1]+8)==0x188);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x981330)),"CMauiBorder"));
        Word(c+0xf8)=0x7f908000u+n;
        if (dump) {
            HookJump(0xb7d2b0,reinterpret_cast<void*>(&Log));
            Call(0x981760,{0,c});
            HookJump(0xb7d2b0,reinterpret_cast<void*>(&Warning));
        }
        Call(0x9819b0,{0,c},{P(batch),1});
        std::printf(" |");
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareTextures();
    unsigned first=maui32::Word(0x18ca4c4);
    for (unsigned fn:{0x1085b50,0x1085b70,0x1085b90,0x1085bb0,0x1085bd0,0x1085bf0,0x1085c00,0x1085c10,0x1085c20}) Call(fn);
    for (unsigned i=0;i<3;++i) mauitest::Check(maui32::Word(0x1577e10+8*i)==first+i+1);
    Call(0xb661b0);
    HookJump(0x43a9d0,reinterpret_cast<void*>(&mauitest::Bind));
    HookJump(0x43aff0,reinterpret_cast<void*>(&mauitest::Quad));
    unsigned temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18ea4b0);
    mauitest::Check(Call(0x981340,{0,P(temp)},{0})==P(temp));
    int status=mauitest::Cases<mauitest::Original>(argc,argv);
    Call(0x10b9380);
    maui32::FinishTextures();
    return status;
}
