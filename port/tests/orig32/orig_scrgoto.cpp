#include "scr_window.h"
#include "../scrgoto_fixture.h"

namespace scrgoto {
using namespace scrwx;
static U prefs[29]{},table[15]{},sizerTable[7]{},handles[9]{},events;
static int __thiscall GetInt(U self,stats32::Text* key,int fallback) {
    Check(self==P(prefs));
    return Read(scrwx::Read(*key),fallback);
}
static void __thiscall SetInt(U self,stats32::Text* key,int n) {
    Check(self==P(prefs));
    Write(scrwx::Read(*key),n);
}
static U Id(U target) {
    for (U i=1;i<=nextHandle;++i) if (handles[i]==target) return i;
    std::abort();
}
static U Control(char kind,U self,U parent,int id,String* label,Point* p,Size* sz,U style,String* name) {
    Check(kind=='D'?!parent:parent==handles[1]);
    Widget(kind,id,label->text,p->x,p->y,sz->width,sz->height,style,name->text);
    handles[nextHandle]=self;
    return self;
}
static U __thiscall Dialog(U self,U parent,int id,String* label,Point* p,Size* sz,U style,String* name) {
    return Control('D',self,parent,id,label,p,sz,style,name);
}
static U __thiscall Label(U self,U parent,int id,String* label,Point* p,Size* sz,U style,String* name) {
    return Control('L',self,parent,id,label,p,sz,style,name);
}
static U __thiscall Button(U self,U parent,int id,String* label,Point* p,Size* sz,U style,U validator,String* name) {
    Check(validator==0x15783d4);
    return Control('B',self,parent,id,label,p,sz,style,name);
}
static U __thiscall Input(U self,U parent,int id,String* label,Point* p,Size* sz,U style,U validator,String* name) {
    Check(validator==0x15783d4);
    return Control('T',self,parent,id,label,p,sz,style,name);
}
static U __thiscall BoxSizer(U self,int orientation) {
    handles[Sizer(orientation)]=self;
    W(self)=P(sizerTable);
    return self;
}
static void __thiscall AddSizer(U self,U child,int p,int f,int b,U data) {
    Check(!data);
    Add('s',Id(self),Id(child),p,f,b);
}
static void __thiscall AddControl(U self,U child,int p,int f,int b,U data) {
    Check(!data);
    Add('c',Id(self),Id(child),p,f,b);
}
static void __thiscall SetDefault(U self) { Default(Id(self)); }
static void __thiscall FitDialog(U self,U d) { Check(Id(d)==1);Fit(Id(self)); }
static void __thiscall SetSizer(U self,U sizer,U old) {
    Set(Id(sizer),old!=0);
    Call(W(events+28),{0,self},{0});
}
static void __thiscall GetPosition(U self,int* x,int* y) { Check(self==handles[1]);Position(*x,*y); }
static void __thiscall EndModal(U self,int code) { Check(self==handles[1]);End(code); }
static String* __thiscall GetValue(U self,String* out) {
    Check(Id(self)==6);
    out->text=Keep(value.c_str());
    return out;
}
static void __thiscall Destroy(U self) {
    Check(self==handles[1]);
    for (U i=2;i<=nextHandle;++i) Call(0xbbc8a0,{},{handles[i]});
    storage.clear();
    Close();
}
static void Start() {
    Prepare();
    for (U a:{0x1066100u,0x1066110u,0x1066120u,0x1066130u,0x1066140u}) Call(a);
    Check(W(0x18cdd2c)==W(0x18cdd3c) && W(0x18cdd30)==W(0x18cdd38));
    prefs[0]=P(table);
    W(0x18f1c90)=P(prefs);
    table[4]=P(Fn(GetInt));table[10]=P(Fn(SetInt));
    sizerTable[5]=P(Fn(AddSizer));sizerTable[6]=P(Fn(AddControl));
    HookJump(0x4cfe90,Fn(Dialog));
    HookJump(0xcef750,Fn(BoxSizer));
    HookJump(0xce0640,Fn(Empty));
    HookJump(0xcf9950,Fn(Empty));
    HookJump(0xcfa080,Fn(Empty));
    HookJump(0xcf8a70,Fn(Label));
    HookJump(0xcfc260,Fn(Input));
    HookJump(0xcf4710,Fn(Button));
    HookJump(0xcef3e0,Fn(FitDialog));
    HookJump(0xccea50,Fn(SetSizer));
    HookJump(0xce2520,Fn(Destroy));
    scrwx::Set(0x1347c9c+0x190,Fn(GetPosition));
    scrwx::Set(0x1347c9c+0x240,Fn(EndModal));
    scrwx::Set(0x12ea7d4+0x220,Fn(SetDefault));
    scrwx::Set(0x12ea50c+0x218,Fn(GetValue));
    events=W(Call(0x4f06e0)+4);
    Check(W(events)==5100 && W(events+20)==~0u && W(events+8)==0x4f05c0 && W(events+28)==0x4f04a0);
}
static std::optional<int> Show() {
    U dialog[94]{};
    U self=P(dialog);
    Check(Call(0x4efd30,{},{self})==self);
    Call(W(events+28),{0,self},{0});
    std::optional<int> line;
    if (Modal()==5100) {
        Call(W(events+8),{0,self},{0});
        line=int(Call(0x4f05e0,{},{self}));
    }
    if (trial%2) Call(0x4f0490,{0,self});
    else Call(0x4f06b0,{0,self},{0});
    return line;
}
} // namespace scrgoto
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return scrgoto::Run(argc>1?unsigned(std::atoi(argv[1])):512);
}
