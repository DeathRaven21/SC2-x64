#include "frontend_scene.h"
#include "gamewindow_prefs.h"
#include "scr_window.h"
#include "../gamewindow_fixture.h"

namespace gamewindow {
using frontend32::Byte;
using frontend32::Word;
using scrwx::Fn;
using scrwx::String;
static U frame,icons,appTable[18],app=P(appTable),events[2],vt[136];

static U __thiscall NewFrame(U self,U parent,int id,String* title,scrwx::Point* p,
                             scrwx::Size* s,U style,String* name) {
    Check(!parent && id==-1 && self==frame);
    Create(title->text,p->x,p->y,s->width,s->height,style,name->text);
    return self;
}
static void __thiscall Minimum(U self,int w,int h,int a,int b,int c,int d) {
    Check(self==frame && a==-1 && b==-1 && c==-1 && d==-1);
    Limit(w,h);
}
static U __thiscall MakeIcon(U self,String* name,int kind,int w,int h) {
    Check(!icons && w==-1 && h==-1);
    Icon(name->text,kind);
    return icons=self;
}
static void __thiscall Install(U self,U icon) { Check(self==frame && icon==icons); }
static void __thiscall Drop(U self) { Check(self==icons);icons=0; }
static void __thiscall SetMax(U self,U on) { Check(self==frame);Maximize(on!=0); }
static bool __thiscall Iconic(U self) { Check(self==frame);return Minimized(); }
static void __thiscall GetPoint(U self,int* x,int* y) { Check(self==frame);Position(*x,*y); }
static void __thiscall Close(U self) { Check(self==P(&app));Exit(); }
static void __thiscall DestroyFrame(U self) { Check(self==frame && Word(frame)==0x13b5e74);Destroy(); }
static void __stdcall Dialog(const char* msg,const char* yes,U f,const char* no,U a,U b,U c,U d,U e,U last) {
    Check(f==0xc5acf0 && !a && !b && !c && !d && !e && last==1);
    Prompt(msg,yes,no);
    if (current.Accept()) Call(f);
}

struct Original {
    frame32::Prefs prefs;
    Original() {
        auto table=Call(0xc9a1a0);
        Check(table==0x133c148 && Word(table)==0x12efbf8);
        auto first=Word(table+4);
        for (U i=0;i<2;++i) {
            U p=first+i*20;
            Check(Word(p)==~0u && Word(p+4)==~0u && !Word(p+12));
            events[i]=Word(p+8);
        }
        Check(events[0]==0xc99a50 && events[1]==0xc99b90 && !Word(first+48));
        vt[0x190/4]=P(Fn(GetPoint));
        vt[0x21c/4]=P(Fn(Iconic));
        Word(0x157841c)=P(&app);
        appTable[17]=P(Fn(Close));
        frontend32::localize=Lookup;
        HookJump(0x4ef130,Fn(NewFrame));
        HookJump(0xccdc20,Fn(Minimum));
        HookJump(0xd08330,Fn(MakeIcon));
        HookJump(0xcdf810,Fn(Install));
        HookJump(0xd08020,Fn(Drop));
        HookJump(0xcf3610,Fn(DestroyFrame));
        HookJump(0xcdf560,Fn(SetMax));
        HookJump(0xc88080,Fn(Dialog));
    }
    void Step(Case c) {
        U local[0x17c/4]{};
        bool heap=(c.seed&256)!=0;
        frame=heap?Call(0xefe00e,{},{sizeof(local)}):P(local);
        scrwx::Point point{c.X(),c.Y()};
        scrwx::Size size{c.Width(),c.Height()};
        std::memset(reinterpret_cast<void*>(frame),0x55,sizeof local);
        Check(Call(0xc99830,{},{frame,P(c.Title()),P(&point),P(&size),c.seed})==frame);
        Check(Word(frame)==0x13b5e74 && !Byte(frame+0x179) && !Byte(frame+0x17a) && !icons);
        Word(frame)=P(vt);
        Byte(0x18cad4e)=c.Configuring();
        Byte(0x18f40c9)=c.Loading();
        Byte(0x18f3b25)=c.Blocked();
        Byte(0x18f7296)=c.Movie();
        Call(0xc99a30,{0,frame},{c.Maximize()});
        Call(events[1],{0,frame},{0});
        Call(events[0],{0,frame},{0});
        Output(prefs.ReadInt("Windows.Main.x",-77),prefs.ReadInt("Windows.Main.y",-88),
            Byte(frame+0x179),Byte(frame+0x17a));
        if (heap || (c.seed&128)) Check(Call(0xc9a140,{0,frame},{heap})==frame);
        else Call(0xc999f0,{0,frame});
        scrwx::storage.clear();
    }
};
} // namespace gamewindow

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    frontend32::Prepare();
    scrwx::Prepare();
    return gamewindow::Run<gamewindow::Original>(argc,argv);
}
