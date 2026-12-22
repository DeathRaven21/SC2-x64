#include "orig32.h"
#include "../scenehud_fixture.h"
#include <cstdarg>

namespace hud {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
template<class F> static U Address(F fn) { return P(reinterpret_cast<void*>(fn)); }
template<class F> static void Hook(U p,F fn) { HookJump(p,reinterpret_cast<void*>(fn)); }
static U view[0xce8/4],batch[0x1c0/4],block[4],font[2];
static U dev[14],manager[26],network[47],render[2];
static U ui[4]{P(manager)},session=P(network),hook=P(render);
static U __thiscall GetWidth(U,U h) { Check(h==Head());return Width(); }
static U __thiscall GetHeight(U,U h) { Check(h==Head());return Height(); }
static void __thiscall Viewport(U,U* pos,U* size,float nearZ,float farZ) {
    Check(!pos[0] && !pos[1] && nearZ==0 && farZ==1);
    Frame(size[0],size[1]);
}
static void __thiscall Before(U,U h,U p) {
    Check(p==P(batch) && block[1]==1);
    UI('b',h);
    if (Flag(11)) Word(0x18ca5d0)=0;
}
static void __thiscall After(U,U h,U p) { Check(p==P(batch) && block[1]==1);UI('a',h); }
static void __stdcall Scenes(U h,U p) { Check(p==P(batch) && block[1]==1);UI('s',h); }
static void __thiscall Hover(U,U p) { Check(p==P(batch));std::printf(" C"); }
static void __thiscall ShowTime(U,U p) { Check(p==P(batch));std::printf(" Q"); }
static void __thiscall ShowStats(U,U p,float x,float y,float dx,float dy) {
    Check(p==P(batch));Network(x,y,dx,dy);
}
static void __thiscall Render(U) { Check(block[1]==1);std::printf(" H"); }
static void __stdcall Select(U p,const char* program) {
    Check(p==P(batch) && block[1]==2);
    std::printf(" S%s",program);
}
static void __stdcall Flush(U p) {
    Check(p==P(batch) && block[1]==2);
    Word(p+0x38)=Word(p+0x34);
    std::printf(" F");
}
static void __cdecl HistoryGraph(U p,float x,float y,float w,float h) {
    Check(p==P(batch));Graph(x,y,w,h,History());
}
static void __cdecl BytesGraph(U p,int x,int y,int w,int h) {
    Check(p==P(batch));Bandwidth(x,y,w,h);
}
extern "C" U* __cdecl HudFont(int size,U* out,const char* name) {
    std::printf(" A%d,%s",size,name);
    font[1]=2;
    *out=P(font);
    return out;
}
extern "C" void __cdecl HudText(float* pos,U self,const char* name,U target,U color) {
    Check(self==P(font) && target==P(batch));
    Text(name,pos[0],pos[1],color);
}
__attribute__((naked)) static void Font() {
    __asm__ volatile("pushl 8(%esp); pushl 8(%esp); pushl %ecx; call _HudFont; addl $12,%esp; ret");
}
__attribute__((naked)) static void Label() {
    __asm__ volatile("pushl 16(%esp); pushl 16(%esp); pushl 16(%esp); pushl 16(%esp);"
                     "pushl %eax; call _HudText; addl $20,%esp; ret $16");
}
static int __cdecl Format(char* out,size_t n,const char* format,va_list args) {
    return _vsnprintf(out,n,format,args);
}
static int __cdecl Exit(void*) { return 0; }

struct Original {
    Original() {
        dev[6]=Address(GetWidth);dev[7]=Address(GetHeight);dev[13]=Address(Viewport);
        Byte(0x1937314)=1;
        Word(0x18f9760)=P(dev);
        manager[19]=Address(Before);manager[20]=Address(After);manager[25]=Address(Hover);
        network[45]=Address(ShowStats);network[46]=Address(ShowTime);
        render[1]=Address(Render);
        Hook(0xb268d0,Scenes);Hook(0x43a590,Select);Hook(0x43c680,Flush);
        Hook(0x519de0,HistoryGraph);Hook(0x9f6f00,BytesGraph);
        Hook(0x429430,Font);Hook(0x42a5c0,Label);
        Hook(0xf21edc,Format);Hook(0xefdfec,Exit);
        block[1]=block[2]=1;
        view[0xc88/4]=P(batch);view[0xc8c/4]=P(block);
    }
    void Execute() {
        std::memset(batch,0,sizeof batch);
        batch[0x38/4]=trial%3?24:0;
        view[0x188/4]=Width()+3;view[0x18c/4]=Height()+7;view[0x190/4]=Head();
        Byte(0x1526872)=Flag(0);Byte(0x18ca590)=Flag(1);Byte(0x18ca591)=Flag(2);
        Byte(0x18ca592)=Flag(3);Byte(0x18ca593)=Flag(4);Byte(0x18ca57d)=Flag(5);
        Byte(0x15268d1)=Flag(6);
        Word(0x18ca5d0)=Flag(7)?P(ui):0;
        Word(0x18f0698)=Flag(8)?P(&session):0;
        ui[3]=Flag(9)?8:0;
        Word(0x18ca554)=Flag(10)?P(&hook):0;
        Word(0x18ca58c)=Bits(Elapsed());Word(0x15268dc)=Bits(History());
        Call(0xa019a0,{0,0,0,0,P(view)});
        Check(block[1]==1 && block[2]==1);
        if (Flag(1)) Check(font[1]==1);
        Matrices(batch+0xcc/4,batch+0x8c/4);
    }
};
} // namespace hud
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return hud::Run<hud::Original>(argc,argv);
}
