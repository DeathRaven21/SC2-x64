#include "scr_window.h"
#include "../bitmapctrl_fixture.h"

namespace bitmapctrl {
using namespace scrwx;
static U data[4][6],images[4][3],slots[60],dc;
static unsigned Index(U bitmap) { return W(bitmap+4)?W(W(bitmap+4)+16):0; }
static void CheckImages() {
    for (unsigned i=0;i<4;++i) {
        Check(!i || data[i][1]==(trial?1u:0u));
        data[i][1]=1;
        data[i][2]=tileW[i];
        data[i][3]=tileH[i];
        data[i][4]=i;
        data[i][5]=i>1?i:0;
        U b=P(images[i]);
        W(b+4)=i?P(data[i]):0;
        std::printf("%d/%d/%d ",int(Call(0x52ce40,{0,b})&255),
                    int(Call(0x52ce60,{0,b})),int(Call(0x52ce70,{0,b})));
    }
}
static void __thiscall DrawTile(U self,U bitmap,int x,int y,U mask) {
    Check(self==P(&dc));
    Draw(Index(bitmap),x,y,mask);
}
static void Tile(unsigned i,int x,int y,int w,int h) {
    int rect[]={x,y,w,h};
    Call(0x52d2b0,{0,0,0,0,0,P(rect)},{P(images[i]),P(&dc)});
}
static void __thiscall NoopOne(U,U arg) { Check(!arg); }
static void __thiscall Release(U bitmap) {
    if (U p=W(bitmap+4)) {
        Check(W(p+4)>1);
        --W(p+4);
    }
    W(bitmap+4)=0;
}
static U __thiscall Copy(U bitmap,U src) {
    Release(bitmap);
    if (U p=W(src+4)) ++W(p+4);
    W(bitmap+4)=W(src+4);
    return bitmap;
}
static U __thiscall NewPanel(U,U parent,int id,Point* p,Size* s,U style,String* name) {
    Create(false,parent,id,0,p->x,p->y,s->width,s->height,style,name->text);
    return 1;
}
static void __thiscall SizeOf(U,int* x,int* y) {
    *x=clientW;*y=clientH;
    std::printf("S");
}
static void __thiscall DestroyPanel(U) { std::printf("p "); }
static void Panel(unsigned parent,int index) {
    U panel[80]{},bitmap[3]{};
    U self=P(panel);
    Check(Call(0x52d360,{},{self,parent,index<0?0:P(bitmap)})==self && W(self)==0x134bd2c);
    U table=Call(0x52d350,{0,self});
    Check(table==0x133f1cc && W(W(table+4)+8)==0x52d430);
    for (unsigned j=0;j<4;++j) {
        if (index>=0) Copy(P(bitmap),P(images[(index+j)%4]));
        U event[9]{};
        event[7]=(trial+j)%2;
        event[8]=P(&dc);
        Call(W(W(table+4)+8),{0,self},{P(event)});
        std::printf("E%d ",int(event[7]));
    }
    Call(0x52d400,{0,self},{0});
    Release(P(bitmap));
}
static U __thiscall NewButton(U self,U parent,int id,U image,Point* p,Size* s,U style,U validator,String* name) {
    Check(validator==0x15783d4);
    Create(true,parent,id,Index(image),p->x,p->y,s->width,s->height,style,name->text);
    Copy(self+0x130,image);
    return 1;
}
static void Snapshot(char op,U self) {
    Update(op,Call(0x52d5a0,{self})&255,Index(self+0x130),Index(self+0x13c),
           data[1][1],data[2][1],data[3][1]);
}
static void __thiscall UpdateImages(U self) { Snapshot('U',self); }
static void __thiscall Refresh(U self,U erase,U rect) {
    Check(erase==1 && !rect);
    Snapshot('R',self);
}
static void __thiscall DestroyButton(U self) { Snapshot('b',self); }
static void Button(unsigned parent,int id,unsigned normal,unsigned selected) {
    U button[92]{};
    U self=P(button);
    Check(Call(0x52d4c0,{},{self,parent,U(id),P(images[normal])})==self && W(self)==0x134bf44);
    U table=Call(0x52d4b0,{0,self});
    Check(table==0x133f1d4 && W(W(table+4)+8)==0x52d6a0);
    Snapshot('N',self);
    Call(0x52d0c0,{P(images[selected]),0,0,0,self});
    for (unsigned j=0;j<9;++j) {
        U event[9]{};
        if (j==5) Call(0x52d090,{P(images[(normal+1)%4]),0,0,0,self});
        if (j%3==2) Call(W(W(table+4)+8),{0,self},{P(event)});
        else Call(0x52d5b0,{0,0,0,0,self},{(trial>>j)&1});
        Snapshot(event[7]?'C':'S',self);
    }
    Call(0x52d570,{0,self},{0});
}
static void Prepare() {
    scrwx::Prepare();
    HookJump(0x4ef090,Fn(Empty));
    HookJump(0xcde5b0,Fn(NoopOne));
    HookJump(0xd0ac20,Fn(Empty));
    HookJump(0xd0ac30,Fn(NewPanel));
    HookJump(0xd0ac40,Fn(DestroyPanel));
    HookJump(0xce0640,Fn(Empty));
    HookJump(0xccada0,Fn(Empty));
    HookJump(0xcc11e0,Fn(Copy));
    HookJump(0xccadb0,Fn(Release));
    HookJump(0xd0ae20,Fn(NewButton));
    HookJump(0xcf47a0,Fn(DestroyButton));
    Set(0x134bd2c+0x198,Fn(SizeOf));
    Set(0x134bf44+0x228,Fn(UpdateImages));
    Set(0x134bf44+0xf0,Fn(Refresh));
    slots[0xd8/4]=P(Fn(DrawTile));
    dc=P(slots);
}
} // namespace bitmapctrl

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bitmapctrl::Prepare();
    return bitmapctrl::Run(argc>1?unsigned(std::atoi(argv[1])):2048);
}
