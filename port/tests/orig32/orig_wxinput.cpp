#include "console.h"
#include "scr_window.h"
#include "../wxinput_fixture.h"

namespace wxinput {
using namespace scrwx;
static U handles[8],sizerTable[22];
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
static void __thiscall MinSize(U self,int x,int y) { Minimum(Id(self),x,y); }
static void __thiscall SetSizer(U self,U sizer,U old) {
    Check(self==handles[1]);
    Assigned(Id(sizer),old!=0);
}
static String* __thiscall GetValue(U self,String* out) {
    out->text=Keep(Entered(Id(self)).c_str());
    return out;
}
static int __thiscall ShowDialog(U self) {
    Check(self==handles[1] && W(W(self)+0xdc)==0x52de20);
    auto result=Modal();
    for (U i=0;i<Transfers();++i) Check((Call(W(W(self)+0xdc),{0,self})&255)==1);
    return result;
}
static void __thiscall Destroy(U self) {
    Check(self==handles[1]);
    for (U i=2;i<=nextHandle;++i) Call(0xbbc8a0,{},{handles[i]});
    handles[1]=0;
    storage.clear();
    Close();
}
static U __thiscall CloseDialog(U self) {
    Check(W(W(self)+4)==0x52ddf0);
    Call(W(W(self)+4),{0,self},{1});
    return 1;
}
static void Command(const char* text) { console32::ExecuteCommand(text); }
static bool Show(const char* title,const char* initial,const char* prompt,std::string& value) {
    console32::TempText out(value.c_str());
    auto result=Call(0x52dee0,{},{P(title),P(initial),P(prompt),P(&out)})&255;
    value=Read(out);
    return result!=0;
}
static void Output(unsigned,const char* text) { Message(text); }
static int Test(unsigned n) {
    scrwx::Prepare();
    console32::SetupCommands();
    sizerTable[0x54/4]=P(Fn(MinSize));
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
    scrwx::Set(0x134c1fc+0x23c,Fn(ShowDialog));
    scrwx::Set(0x134c1fc+0x2c,Fn(CloseDialog));
    scrwx::Set(0x12ea7d4+0x220,Fn(SetDefault));
    scrwx::Set(0x12ea50c+0x218,Fn(GetValue));
    {
        console32::Handler receiver(1,Output);
        receiver.Add();
        Call(0x1067590);
        auto c=console32::FindCommand("wxinputbox");
        Check(c && c->value==0x52df70);
        std::printf("%s %s\n",c->name,c->help);
        Run(n);
        Call(0x109ca60);
        Check(!console32::FindCommand("wxinputbox") && !handles[1]);
    }
    console32::FinishCommands();
    return 0;
}
} // namespace wxinput

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return wxinput::Test(argc>1?unsigned(std::atoi(argv[1])):512);
}
