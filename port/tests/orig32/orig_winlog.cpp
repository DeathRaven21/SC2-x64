#include "console.h"
#include "log_fixture.h"
#include "scr_window.h"
#include "../winlog_fixture.h"

static bool ScriptLine(int,int,const std::string&,const std::vector<std::string>&,int) { return false; }
namespace winlog {
using namespace scrwx;
using stats32::Text;
struct Record { int kind;unsigned depth;int category;Text text; };
static_assert(sizeof(Record)==40);
static constexpr U target=0x18cefc0;
static U slots[32];
static U __thiscall DisplayWindow(U self,U on) {
    Check(self==W(target+8));
    Display((on&255)!=0);
    W(self+0xcc)=visible?2:0;
    return 1;
}
static U __stdcall CreateWindowFake(U self) {
    NewWindow();
    W(self)=P(slots);
    W(self+0xcc)=0;
    return self;
}
static void __thiscall Post(U self,U event) {
    Check(self==W(target+8) && W(event)==0x134ba18);
    U copy=Call(W(W(event)+16),{0,event});
    Check(copy && copy!=event && W(copy)==W(event));
    Posted(int(W(copy+12)),int(W(copy+20)));
    Call(W(W(copy)+4),{0,copy},{1});
}
static void Records() {
    Record value{},copy{};
    Text text{};
    stats32::Init(text,"window nested diagnostics");
    Call(0x5247e0,{1,2,0,0,P(&value)},{3,P(&text)});
    Call(0x529ea0,{P(&value),0,0,0,P(&copy)});
    stats32::Take(text);
    Check(copy.kind==1 && copy.depth==2 && copy.category==3 && Read(copy.text)=="window nested diagnostics");
    stats32::Vector<Record> records{};
    auto v=P(&records);
    for (int i=0;i<4;++i) {
        value.category=i;
        Call(0x527bf0,{v},{P(&value)});
    }
    U begin=0,end=0;
    Call(0x527ba0,{P(&begin),v});
    Call(0x527bb0,{P(&end),v});
    Check(begin==P(records.begin) && end==P(records.end) && Call(0x527bc0,{v})==4);
    Check(Call(0x527be0,{2,v})==P(records.begin+2));
    Call(0x52b6b0,{end,begin});
    Call(0x52b8a0,{end,end-40},{begin});
    Call(0x52b420,{begin,0,0,0,0,P(&copy)},{begin+40});
    for (auto* p=records.begin;p!=records.end;++p) Row(p->kind,p->depth,p->category,Read(p->text));
    Call(0x527b60,{0,0,0,0,v});
    Call(0x526480,{0,0,0,0,P(&value)});
    Call(0x52b6f0,{0,0,0,0,P(&copy)});
}
static void Begin() {
    scrwx::Prepare();
    InitLog();
    console32::SetupCommands();
    slots[0x7c/4]=P(Fn(DisplayWindow));
    HookJump(0x5251a0,Fn(CreateWindowFake));
    HookJump(0xcc65d0,Fn(Post));
    for (U addr:{0x10674b0u,0x10674e0u,0x1067500u,0x1067540u}) Call(addr);
    Check(W(target)==0x134ba30 && W(target+4) && W(0x18cef9c)==10000);
    for (const char* name:{"WIN_ShowLogDialog","WIN_ToggleLogDialog"})
        std::printf("%s %s\n",name,console32::FindCommand(name)->help);
    U event[8]{},copy[8]{};
    Call(0x524700,{0,0,0,0,P(event)});
    Call(0x5247b0,{P(event),0,0,0,P(copy)});
    Check(copy[3]==10000 && !copy[5]);
    Call(0x5247d0,{0,P(copy)});
    Call(0x5247d0,{0,P(event)});
}
static void Create() { Call(0x524c20); }
static void Destroy() {
    auto p=W(target+8);
    Call(0x5276a0,{0,0,0,0,target});
    Check(p && !W(target+8));
    std::free(reinterpret_cast<void*>(p));
    DropWindow();
}
static void Execute(const char* s) { console32::ExecuteCommand(s); }
static void Toggle() { Call(0x527700); }
static void Show(bool on) { Call(0x527730,{},{U(on)}); }
static void Message(int category,const std::string& text,const List& scopes,int previous) {
    Text t{};
    stats32::Init(t,text.c_str());
    Text data[8]{};
    for (unsigned i=0;i<scopes.size();++i) stats32::Init(data[i],scopes[i].c_str());
    stats32::Vector<Text> entries{0,data,data+scopes.size(),data+scopes.size()};
    Call(0x527820,{0,target},{U(category),P(&t),P(&entries),U(previous)});
    for (unsigned i=0;i<scopes.size();++i) stats32::Take(data[i]);
    stats32::Take(t);
}
static void Context() {
    L_open(0,"app");
    L_write(1,"boot");
    L_open(1,"simulation");
    L_write(2,"unit");
    L_write(1,"ok");
    L_close(1);
    L_close(0);
}
static unsigned Drain() {
    Call(0x527a30,{0,target});
    Check(W(target+0x28)==W(target+0x2c));
    auto& history=*reinterpret_cast<stats32::Vector<Record>*>(target+12);
    for (auto* p=history.begin;p!=history.end;++p) Row(p->kind,p->depth,p->category,Read(p->text));
    return unsigned(history.end-history.begin);
}
static std::wstring Format(unsigned i) {
    String out{};
    Call(0x524aa0,{0,0,0,0,P(&out)},{P("line %u/%s"),i,P("\xc3\xa9")});
    return out.text;
}
static void Finish() {
    Call(0x109ca10);
    Call(0x109c9e0);
    Call(0x109c9d0);
    Check(!W(target+4) && !console32::FindCommand("WIN_ToggleLogDialog") &&
            !console32::FindCommand("WIN_ShowLogDialog"));
    Call(0x524820);
    Call(0x5248e0,{0,target},{0});
    console32::FinishCommands();
}
} // namespace winlog
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return winlog::Run(argc>1?unsigned(std::atoi(argv[1])):768);
}
