#include "scr_window.h"
#include "../managed_fixture.h"

namespace managed {
using namespace scrwx;
static U windows[24],extra[24][2],splashSlots[2];
static U __thiscall Construct(U self,U parent,int id,String* title,Point* p,Size* size,
                              U style,String* name) {
    Check(!parent);
    W(self+4)=index;
    Create(style==0x20400e40,index,id,title->text,p->x,p->y,size->width,size->height,style,name->text);
    return self;
}
static U __thiscall Destroy(U self) {
    auto i=W(self+4);
    Check(!W(self+(isFrame[i]?0x178:0x170)) && !extra[i][0]);
    OnDelete(isFrame[i],i);
    return 0;
}
static U __thiscall QueueWindow(U self) { Queue(W(self+4));return 1; }

static void Add(unsigned i,bool frame,int w,int h) {
    String title{Keep(frame?L"Frame\u03b1":L"Dialog\u03b2")},name{Keep(L"fixture")};
    Size size{w,h};
    U self=P(std::calloc(1,0x17c));
    if (frame) Call(0x525020,{0,P(&size),P(&title)},{self,P(&name)});
    else Call(0x524ea0,{0,P(&title)},{self,P(&name)});
    Check(W(self)==(frame?0x134b78cu:0x134b544u));
    windows[i]=self;
    auto count=Call(frame?0x527de0:0x527d20);
    bool found=false;
    for (U j=0;j<count;++j) {
        auto link=Call(frame?0x527df0:0x527d30,{j});
        if (Call(frame?0x527fd0:0x527f10,{link})==self) found=true;
    }
    Check(found);
    U ref=P(extra[i]);
    Call(frame?0x527f30:0x527e70,{ref,self});
    Check(Call(frame?0x527fe0:0x527f20,{ref})==self);
    if (trial%3==2) {
        Call(frame?0x527f80:0x527ec0,{ref,0});
        Check(!extra[i][0]);
        Call(frame?0x527f80:0x527ec0,{ref,self});
    }
}
static void Drop(unsigned i) {
    auto self=windows[i];
    bool frame=isFrame[i];
    Check(self && (!extra[i][0] || extra[i][0]==self+(frame?0x178:0x170)));
    if (trial%4==1) {
        Call(frame?0x527f60:0x527ea0,{0,P(extra[i])});
        extra[i][0]=extra[i][1]=0;
    }
    if ((trial+i/2)%2) Call(frame?0x525150:0x524fd0,{0,self},{1});
    else {
        Call(frame?0x525170:0x524ff0,{0,self});
        std::free(reinterpret_cast<void*>(self));
    }
    windows[i]=0;
}
static void Clear() { Call(0x5249a0); }

static U __thiscall CopyString(String* self,const wchar_t* s) { self->text=Keep(s);return P(self); }
static void __cdecl Register(U handler) {
    Check(handler==W(0x18f8328) && W(handler)==0x12e882c && W(handler+20)==15);
    Png();
}
static const char* path;
static U __thiscall Narrow(String* self,const char* text,U conversion,U n) {
    Check(conversion==0x14fe5f8 && n==U(-101));
    path=text;
    self->text=Keep(L"fixture");
    return P(self);
}
static U __thiscall LoadImage(U self,String* file,U type) {
    Check(!std::wcscmp(file->text,L"fixture"));
    W(self+4)=Load(path,type)?1:0;
    return W(self+4);
}
static BOOL WINAPI Bounds(HWND owner,RECT* rect) {
    Check(!owner);
    int l,t,r,b;
    auto ok=Screen(l,t,r,b);
    *rect={l,t,r,b};
    return ok;
}
static U __thiscall Image(U self,U out) {
    Check(W(self+4)==1);
    W(out+4)=1;
    return out;
}
static U __thiscall Scaled(U self,U out,int w,int h) {
    Check(W(self+4)==1);
    width=w;
    height=h;
    W(out+4)=2;
    return out;
}
static U __thiscall Copy(U self,U source) { W(self+4)=W(source+4);return self; }
static U __thiscall Bitmap(U self,U image,int depth) {
    Check(W(image+4)==2);
    Scale(width,height,depth);
    W(self+4)=2;
    return 1;
}
static void __thiscall FreeBitmap(U self) { if (W(self+4)) ReleaseBitmap(W(self+4)); }
static U __thiscall Splash(U self,U bitmap,int placement,int timeout,U parent,int id,
                           Point* point,Size* size,U style) {
    Check(!parent && W(bitmap+4)==2);
    W(self)=P(splashSlots);
    W(self+4)=Show(placement,timeout,id,point->x,point->y,size->width,size->height,style);
    return self;
}
static U __thiscall DestroySplash(U self,U flags) {
    Check(flags==1 && W(0x18ceff4)==self);
    Close(W(self+4));
    std::free(reinterpret_cast<void*>(self));
    return self;
}
static void Open(const char* name) {
    Call(0x524c30,{},{P(name)});
    Check(bool(W(0x18ceff4))==shown);
    Call(0x528020,{0,0,0,0,W(0x18ceff4)});
}
static void Hide() { Call(0x524e80);Check(!W(0x18ceff4)); }
static int __cdecl IgnoreExit(void*) { return 0; }
static void Begin() {
    Check(Call(0x527cf0)==0x18cefa0 && Call(0x527db0)==0x18cefb0);
    Check(Call(0x527ff0)==0x18ceff4);
    Call(0x10674c0);
    Call(0x10674d0);
    Call(0x1067580);
}
static void End() {
    Call(0x109ca40);
    W(0x18ceff4)=0;
    Call(0x109c9c0);
    Call(0x109c9b0);
    Check(!W(0x18cefa4) && !W(0x18cefb4));
    std::free(reinterpret_cast<void*>(W(0x18f8328)));
    W(0x18f8328)=0;
    storage.clear();
}
static void Setup() {
    scrwx::Prepare();
    HookJump(0xefdfec,Fn(IgnoreExit));
    HookJump(0x4cfe90,Fn(Construct));
    HookJump(0x4ef130,Fn(Construct));
    HookJump(0xce2520,Fn(Destroy));
    HookJump(0xcf3610,Fn(Destroy));
    HookJump(0xcdebb0,Fn(QueueWindow));
    HookJump(0xcbf300,Fn(CopyString));
    HookJump(0xcdb030,Fn(Register));
    HookJump(0xcbefa0,Fn(Narrow));
    HookJump(0xccada0,Fn(Empty));
    HookJump(0xcccd40,Fn(LoadImage));
    HookJump(0xccadc0,Fn(Image));
    HookJump(0xcda380,Fn(Scaled));
    HookJump(0xcc11e0,Fn(Copy));
    HookJump(0xcc1150,Fn(Empty));
    HookJump(0xccc180,Fn(Bitmap));
    HookJump(0xccadb0,Fn(FreeBitmap));
    HookJump(0xd0a930,Fn(Splash));
    splashSlots[1]=P(Fn(DestroySplash));
    SetImport(0x10c58ac,Fn(Bounds));
}
} // namespace managed

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    managed::Setup();
    return managed::Run(argc>1?unsigned(std::atoi(argv[1])):512);
}
