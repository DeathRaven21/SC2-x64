#include "maui_textures.h"
#include "../mauiscroll_fixture.h"

namespace mauitest {
using namespace maui32;
static void __stdcall Bind(U* ref) {
    U t=ref[0];
    if (Word(t+12)==2) std::printf(" #%08x",Word(t+32));
    else std::printf(" %s",reinterpret_cast<const char*>(Word(t+64)<16?t+44:Word(t+44)));
}
struct Point { float x,y,z;U color;float u,v; };
static void __stdcall Quad(Point* a,Point* b,Point* c,Point* d) {
    for (auto* v:{a,b,c,d}) Vertex(v->x,v->y,v->z,v->color,v->u,v->v);
}
static void __stdcall Pointer(U site,U capture) { Check(site==4 && capture); }
struct Original : TextureState {
    void Draw(U n) {
        U c=FirstChild(),ref[2]{},batch[0x160/4]{};
        Check(Word(c)==0x1391484);
        Call(0x9aad80,{0,c},{P(ref)});
        Check(ref[0]==c && ref[1]==0x18ec428 && Word(ref[1]+8)==0x16c);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x9aae30)),"CMauiScrollbar"));
        Check(Word(c+0x168)==(n&1) && Call(0x9ad040)==ref[1]);
        Word(c+0xf8)=0x7f908000u+n;
        Call(0x9ab2a0,{0,c},{P(batch),1});
        std::printf(" |");
    }
    void Event(int type,int key,float x,float y,int wheel) {
        U c=FirstChild(),event[16]{},frame[0x144/4]{};
        frame[0x140/4]=4;
        Word(c+0x100)=P(frame);
        Call(0x983120,{P(event)});
        event[0]=U(type);event[6]=U(key);
        event[2]=Bits(x);event[3]=Bits(y);event[4]=U(wheel);
        bool handled=(Call(0x9abcb0,{0,c},{P(event)})&255)!=0;
        bool drag=Call(0x98d560)==c+0x130;
        Word(c+0x100)=root;
        std::printf(" E%d%d",handled,drag);
        if (drag) {
            std::printf(" %08x/%08x",Word(c+0x160),Word(c+0x164));
            event[2]=Bits(x+9.25f);
            event[3]=Bits(y-8.75f);
            Call(0x9abf00,{0,c+0x130},{P(event)});
            Call(0x9abff0,{0,c+0x130},{P(event)});
            Check(Call(0x98d560)==c+0x130);
            Call(0x98d580,{},{0});
        }
    }
    void Direct(U n) {
        U c=FirstChild();
        Check(Call(0x9ab170,{c})==root);
        Call(0x9ab160,{c,0});
        Check(!Call(0x9ab170,{c}));
        float range[]{-2.5f,17.5f,float(n),float(n+2)},first=3.5f,last=-1.75f;
        U a[2]{};
        Call(0x9ac010,{0,P(&last),P(&first)},{P(range),P(a),P(a+1)});
        std::printf(" %08x/%08x",a[0],a[1]);
    }
    void TearDown() {
        Call(0x9ad610,{0,FirstChild()+0x130},{1});
        Check(Word(root+0x44)==root+0x40);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareTextures();
    unsigned first=maui32::Word(0x18ca4c4);
    for (unsigned fn:{0x1086dd0,0x1086df0,0x1086e10,0x1086e30,0x1086e40,0x1086e50,
                      0x1086e60,0x1086e70,0x1086e80,0x1086e90}) Call(fn);
    mauitest::Check(maui32::Word(0x1577e88)==first+1);
    Call(0xb661b0);
    HookJump(0x43a9d0,reinterpret_cast<void*>(&mauitest::Bind));
    HookJump(0x43aff0,reinterpret_cast<void*>(&mauitest::Quad));
    HookJump(0x9b7070,reinterpret_cast<void*>(&mauitest::Pointer));
    unsigned temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18ec428);
    mauitest::Check(Call(0x9aae40,{0,P(temp)},{0})==P(temp));
    int status=mauitest::Cases<mauitest::Original>(argc,argv);
    Call(0x10b9a70);
    maui32::FinishTextures();
    return status;
}
