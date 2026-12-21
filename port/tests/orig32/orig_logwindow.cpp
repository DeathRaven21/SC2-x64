#include "scr_window.h"
#include "../winlog_window_fixture.h"

namespace logui {
using namespace scrwx;
using stats32::Text;
static U dialogPtr,events,group,mainSizer,optionsSizer,logText,filterText;
static U sizerTable[7],prefs[29],table[14];
static constexpr U target=0x18cefc0;
static std::vector<U> owned;
static void Event(unsigned i) { Call(W(events+i*20+8),{0,dialogPtr},{0}); }

static U __thiscall ReadFlag(U self,Text* k,U fallback) {
    Check(self==P(prefs));
    return ReadBool(Read(*k),fallback!=0);
}
static int __thiscall ReadNumber(U self,Text* k,int fallback) {
    Check(self==P(prefs));
    return ReadInt(Read(*k),fallback);
}
static Text* __thiscall ReadText(U self,Text* out,Text* k,Text* fallback) {
    Check(self==P(prefs));
    stats32::Init(*out,ReadString(Read(*k),Read(*fallback)).c_str());
    return out;
}
static void __thiscall WriteFlag(U self,Text* k,U value) {
    Check(self==P(prefs));WriteBool(Read(*k),(value&255)!=0);
}
static void __thiscall WriteNumber(U self,Text* k,int value) {
    Check(self==P(prefs));WriteInt(Read(*k),value);
}
static void __thiscall WriteText(U self,Text* k,Text* v) {
    Check(self==P(prefs));WriteString(Read(*k),Read(*v));
}
static U Control(char kind,U self,U parent,int id,String* title,Point* p,scrwx::Size* s,U style,String* name) {
    Widget(kind,id,title->text,p->x,p->y,s->width,s->height,style,name->text);
    if (kind!='D') {
        Check(parent==dialogPtr);
        owned.push_back(self);
    }
    W(self+0x28)=U(id);
    return self;
}
static U __thiscall Dialog(U self,U parent,int id,String* title,Point* p,scrwx::Size* s,U style,String* name) {
    Check(!parent);
    dialogPtr=self;
    std::memset(reinterpret_cast<void*>(self),0,0x1cc);
    return Control('D',self,parent,id,title,p,s,style,name);
}
static U __thiscall Group(U self,U parent,int id,String* title,Point* p,scrwx::Size* s,U style,String* name) {
    group=self;
    return Control('G',self,parent,id,title,p,s,style,name);
}
static U __thiscall Child(U self,U parent,int id,String* title,Point* p,scrwx::Size* s,U style,U validator,String* name) {
    Check(validator==0x15783d4);
    char kind=id==906?'B':id==905?'F':id==-1?'O':'c';
    if (kind=='O') {
        logText=self;
        W(self+0xcc)=output?2:0;
        W(self+0x108)=0x331;
    }
    if (kind=='F') filterText=self;
    return Control(kind,self,parent,id,title,p,s,style,name);
}
static U __thiscall CreateSizer(U self,int orientation) {
    mainSizer=self;
    W(self)=P(sizerTable);
    Sizer(false,orientation);
    owned.push_back(self);
    return self;
}
static U __thiscall OptionsSizer(U self,U box,int orientation) {
    Check(box==group);
    optionsSizer=self;
    W(self)=P(sizerTable);
    Sizer(true,orientation);
    owned.push_back(self);
    return self;
}
static void __thiscall ChildSizer(U self,U child,int p,int f,int b,U data) {
    Check(self==mainSizer && child==optionsSizer && !data);
    Add(false,-2,p,f,b);
}
static void __thiscall ChildControl(U self,U child,int p,int f,int b,U data) {
    Check(!data && (self==mainSizer || self==optionsSizer));
    Add(self==optionsSizer,int(W(child+0x28)),p,f,b);
}
static void __thiscall Install(U self,U sizer,U old) {
    Check(self==dialogPtr && sizer==mainSizer);
    SetSizer((W(self+0xcc)&1)!=0,old!=0);
}
static void __thiscall Hints(U self,U parent) {
    Check(self==mainSizer && parent==dialogPtr);std::putchar('h');
}
static U __thiscall Fit(U self,U out,U parent) {
    Check(self==mainSizer && parent==dialogPtr);std::putchar('z');return out;
}
static void __thiscall SetWindowRect(U self,int x,int y,int w,int h,int f) {
    Check(self==dialogPtr);SetRect(x,y,w,h,f);
}
static void __thiscall PositionOf(U self,int* x,int* y) { Check(self==dialogPtr);Position(*x,*y); }
static void __thiscall SizeOf(U self,int* w,int* h) { Check(self==dialogPtr);Size(*w,*h); }
static void __thiscall SizeEvent(U self,U) { Check(self==dialogPtr);std::putchar('e'); }
static void __thiscall SetCheck(U self,U value) { SetChecked(int(W(self+0x28)),value!=0); }
static U __thiscall GetCheck(U self) { return Checked(int(W(self+0x28))); }
static void __thiscall SetInput(U self,String* text) { Check(self==filterText);SetFilter(text->text); }
static String* __thiscall GetInput(U self,String* out) {
    Check(self==filterText);
    out->text=Keep(GetFilter());
    return out;
}
static void __thiscall ClearText(U self) { Check(self==logText);std::putchar('E'); }
static void __thiscall Visible(U self,U on) {
    Check(self==logText || self==dialogPtr);
    Show(self==dialogPtr,(on&255)!=0);
    W(self+0xcc)=(W(self+0xcc)&~2u)|((on&1)<<1);
}
static U __thiscall Color(U self,U r,U g,U b) {
    W(self)=r;W(self+4)=g;W(self+8)=b;
    return self;
}
static U __thiscall CopyColor(U self,U src) {
    std::memcpy(reinterpret_cast<void*>(self),reinterpret_cast<void*>(src),12);
    return self;
}
static U __thiscall Style(U self,U value) {
    Check(self==logText);
    TextColor(W(value),W(value+4),W(value+8));
    return 1;
}
static void __thiscall AppendText(U self,String* text) { Check(self==logText);Append(text->text); }
static int __thiscall LastPos(U self) { Check(self==logText);return Last(); }
static U __stdcall Send(U handle,U msg,U arg,U data) {
    Check(handle==0x331 && !data);
    Scroll(msg,arg);
    return 0;
}
static void __thiscall Post(U self,U event) {
    Check(self==dialogPtr && W(event+12)==W(0x18cef9c));
    std::putchar('p');
}
static void __thiscall Destroy(U self) {
    Check(self==dialogPtr && !W(target+8));
    std::putchar('X');
    for (auto p:owned) std::free(reinterpret_cast<void*>(p));
    owned.clear();
}
static U __thiscall IgnoreCopy(U self,U) { return self; }
static void __cdecl Once() {}
static int __cdecl AtExit(void*) { return 0; }
static void Setup() {
    Prepare();
    HookJump(0x47b920,Fn(Once));
    HookJump(0xefdfec,Fn(AtExit));
    HookJump(0xf05a6b,Fn(&_stricmp));
    Call(0x10674b0);
    prefs[0]=P(table);
    W(0x18f1c90)=P(prefs);
    W(0x18f207c)=P(prefs);
    table[3]=P(Fn(ReadFlag));
    table[4]=P(Fn(ReadNumber));
    table[7]=P(Fn(ReadText));
    table[9]=P(Fn(WriteFlag));
    table[10]=P(Fn(WriteNumber));
    table[13]=P(Fn(WriteText));
    sizerTable[5]=P(Fn(ChildSizer));
    sizerTable[6]=P(Fn(ChildControl));
    HookJump(0x4cfe90,Fn(Dialog));
    HookJump(0xce2520,Fn(Destroy));
    HookJump(0xcef750,Fn(CreateSizer));
    HookJump(0xcef7b0,Fn(OptionsSizer));
    HookJump(0xce0640,Fn(Empty));
    HookJump(0xcf9950,Fn(Empty));
    HookJump(0xcfa080,Fn(Empty));
    HookJump(0xd0a060,Fn(Group));
    HookJump(0xd09d90,Fn(Child));
    HookJump(0xcf4710,Fn(Child));
    HookJump(0xcfc260,Fn(Child));
    HookJump(0xccea50,Fn(Install));
    HookJump(0xcef3e0,Fn(Hints));
    HookJump(0xcef320,Fn(Fit));
    HookJump(0xcdecf0,Fn(SizeEvent));
    HookJump(0xcc22f0,Fn(Color));
    HookJump(0xcc2340,Fn(CopyColor));
    HookJump(0x4f5bd0,Fn(IgnoreCopy));
    HookJump(0xcc41b0,Fn(Empty));
    HookJump(0xcc2410,Fn(Empty));
    HookJump(0xcc65d0,Fn(Post));
    SetImport(0x10c58a8,Fn(Send));
    Set(0x134ba3c+0x7c,Fn(Visible));
    Set(0x134ba3c+0x190,Fn(PositionOf));
    Set(0x134ba3c+0x194,Fn(SizeOf));
    Set(0x134ba3c+0x1a0,Fn(SetWindowRect));
    Set(0x12eae6c+0x218,Fn(SetCheck));
    Set(0x12eae6c+0x21c,Fn(GetCheck));
    Set(0x12ea50c+0x218,Fn(GetInput));
    Set(0x12ea50c+0x21c,Fn(SetInput));
    Set(0x12ea50c+0x7c,Fn(Visible));
    Set(0x12ea50c+0xf8,Fn(ClearText));
    Set(0x12ea50c+0x25c,Fn(AppendText));
    Set(0x12ea50c+0x268,Fn(Style));
    Set(0x12ea50c+0x2b0,Fn(LastPos));
    events=W(Call(0x524810)+4);
    Check(W(events+8)==0x527390 && W(events+7*20+8)==0x526370);
}
static void Begin() {
    W(0x16875a0)=1+trial%2;
    W(0x16875a4)=P(args);
    Call(0x524820);
}
static void Open() {
    Call(0x527a30,{0,target});
    Call(0x527750);
    Check(dialogPtr==W(target+8));
}
static void Message(int category,const char* value,const List& scopes,unsigned previous) {
    Text t{};
    stats32::Init(t,value);
    Text data[8]{};
    for (unsigned i=0;i<scopes.size();++i) stats32::Init(data[i],scopes[i].c_str());
    stats32::Vector<Text> entries{0,data,data+scopes.size(),data+scopes.size()};
    Call(0x527820,{0,target},{U(category),P(&t),P(&entries),previous});
    for (unsigned i=0;i<scopes.size();++i) stats32::Take(data[i]);
    stats32::Take(t);
}
static void End() {
    if (trial%2) Call(0x526280,{0,dialogPtr},{1});
    else {
        Call(0x5262a0,{},{dialogPtr});
        std::free(reinterpret_cast<void*>(dialogPtr));
    }
    Call(0x109c9b0);
    Call(0x109c9d0);
    storage.clear();
}
} // namespace logui
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return logui::Run(argc>1?unsigned(std::atoi(argv[1])):256);
}
