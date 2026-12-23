#include "classic_locale.h"
#include <memory>
#include "console.h"
#include "user_order.h"
#include "../gameapplicationconsole_fixture.h"

namespace applicationconsole {
using bvser32::Word;
template<class T> static void* Fn(T fn) { return reinterpret_cast<void*>(fn); }
static U catalog[3],bps[3][0x900/4];
static bool active;
static U __cdecl ScriptState() { return UserState()?1:0; }
static U __thiscall Query(U) { return P(catalog); }
static U __cdecl OpenTrace(const char* name,const char* mode) {
    Check(!active);
    active=Open(name,mode);
    return active?17:0;
}
static U __cdecl WriteTrace(const void* bytes,U size,U count,U file) {
    Check(active && file==17);
    Write(bytes,size*count);
    return count;
}
static U __cdecl CloseTrace(U file) {
    Check(active && !Word(0x18cad38) && file==17);
    active=false;
    Close();
    return 0;
}
static U __stdcall Counter(std::int64_t* p) { *p=Rate();return 1; }
static void __stdcall TraceLock(U address) { Check(address==0x18ca44c); }
static U __cdecl Reference(U* out,U bp) { out[0]=bp;out[1]=41;return P(out); }
static void __cdecl Dialog(U* ref,const char* title) {
    Check(ref[1]==41);
    for (U i=0;i<3;++i) if (ref[0]==P(bps[i])) { Edit(i,title);return; }
    Check(false);
}
static void Output(U,const char* text) { Print(text); }
static stats32::Text& Text(U p) { return *reinterpret_cast<stats32::Text*>(p); }
struct Original {
    U rulesTable[11]{},rules=P(rulesTable),view[0x500/4]{};
    U head[12]{},nodes[3][12]{};
    orders32::Unit units[3];
    std::unique_ptr<orders32::Selection> selected;
    console32::Handler handler{1,Output};
    Original() {
        console32::SetupCommands();
        handler.Add();
        for (auto& c:names) Call(c.setup);
        HookJump(0xf0124c,Fn(OpenTrace));
        HookJump(0xf01469,Fn(WriteTrace));
        HookJump(0xf00d0b,Fn(CloseTrace));
        SetImport(0x10c5468,Fn(Counter));
        SetImport(0x10c5494,Fn(TraceLock));
        SetImport(0x10c5490,Fn(TraceLock));
        HookJump(0x5a3630,Fn(Reference));
        HookJump(0x4d0d50,Fn(Dialog));
        HookJump(0xac1100,Fn(ScriptState));
        HookJump(0x4e8cc0,Fn(ShowWindowEvent));
        rulesTable[10]=P(Fn(Query));
        view[0x30/4]=P(&rules);
        catalog[1]=P(head);
        head[11]=0x101;
        for (U i=0;i<3;++i) {
            auto* row=nodes[i];
            row[0]=i==1?P(nodes[0]):P(head);
            row[1]=i==1?P(head):P(nodes[1]);
            row[2]=i==1?P(nodes[2]):P(head);
            row[10]=P(bps[i]);
            row[11]=i==1;
            stats32::Init(Text(P(row)+12),ids[i]);
            stats32::Init(Text(P(bps[i])+8),ids[i]);
            stats32::Init(Text(P(bps[i])+0x24),"Mark description");
            stats32::Init(Text(P(bps[i])+0x480),titles[i]);
            U ref[2]{};
            Check(Call(0xca4750,{P(bps[i]),0,0,0,P(ref)})==P(ref));
            Check(ref[0]==P(bps[i]) && ref[1]==41);
            units[i].Init(i+1);
            units[i].data[0x1ac/4]=P(bps[i]);
        }
    }
    void DescribeCommand(const char* name) {
        auto* c=console32::FindCommand(name);
        Check(c);
        Describe(c->name,c->help);
    }
    void Begin() {
        for (U i=0;i<3;++i) head[i]=Units()?P(nodes[i]):P(head);
        catalog[2]=Units()?3:0;
        Word(0x18ca63c)=Session()?P(view):0;
        selected=std::make_unique<orders32::Selection>();
        for (U i=0;i<Selection();++i) selected->Append(units[2-i].Address());
        std::memcpy(view+0x4cc/4,selected->data,sizeof(selected->data));
    }
    void Dispatch(const char* name,const std::vector<std::string>& values) {
        console32::TempArgs args;
        args.Push(name);
        for (auto& s:values) args.Push(s.c_str());
        Call(console32::FindCommand(name)->value,{},{P(&args)});
    }
    ~Original() {
        Check(!active && !Word(0x18cad38));
        Word(0x18ca63c)=0;
        for (U i=0;i<3;++i) {
            stats32::Take(Text(P(nodes[i])+12));
            for (U offset:{8,0x24,0x480}) stats32::Take(Text(P(bps[i])+offset));
        }
        for (auto& c:names) {
            Call(c.release);
            Check(!console32::FindCommand(c.name));
        }
        handler.Remove();
        console32::FinishCommands();
    }
};
} // namespace applicationconsole
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return applicationconsole::Run<applicationconsole::Original>(argc,argv);
}
