#include "console.h"
#include "script_state.h"
#include "vector_unwind.h"
#include "../keymap_fixture.h"

namespace keymap {
static U& W(U p) { return *reinterpret_cast<U*>(p); }
static bool disabled;
static bool __cdecl Option(const char* name,U count) {
    Check(!std::strcmp(name,"/disableconsole") && !count);
    return disabled;
}
static void __stdcall Enter(bool shift,bool control,bool alt) { Return(shift,control,alt); }
static void __cdecl Capture(const console32::Args* args) {
    for (auto* p=args->begin;p!=args->end;++p) std::printf(" [%s]",p->c_str());
}
static void __thiscall WindowBase(U* self) { *self=0; }

// Exercise the tree operations also used outside the four commands, including
// failed unique insertions and range erases with the endpoints in the tree.
static void Containers() {
    vector32::Cleanup(0xa3a110,{0xa3a181});
    Call(0xa39b30,{},{0}); // stateless allocator copy
    for (int pass=0;pass<3;++pass) for (bool repeat:{false,true}) {
        U tree[3]{};
        if (repeat) {
            tree[1]=Call(0xa3a1c0);
            W(tree[1])=W(tree[1]+4)=W(tree[1]+8)=tree[1];
            *reinterpret_cast<unsigned char*>(tree[1]+21)=1;
        } else Check(Call(0xa382b0,{0,0,0,0,P(tree)})==P(tree));
        struct Entry { U key;console32::Text value; } item{};
        stats32::Init(item.value,"longer than the inline string");
        for (U id:{4,1,7,8,6,5,3,2,7,1}) {
            U result[2]{},old=tree[2];
            item.key=id;
            Call(repeat?0xa39ba0:0xa397a0,{P(tree)},{P(result),P(&item)});
            Check(W(result[0]+12)==id && (result[1]&255)==tree[2]-old);
        }
        Check(tree[2]==8);
        Call(0xa38ca0,{0,0,0,0,P(&item)});
        Check(!item.value.size && item.value.capacity==15);
        U head=tree[1],root=W(head+4),it=W(head);
        Check(Call(repeat?0xa393e0:0xa39010,{root})==W(head+8));
        Check(Call(repeat?0xa39400:0xa39030,{root})==it);
        U first=0,last=0;
        for (U i=1;i<=8;++i) {
            Check(W(it+12)==i);
            if (i==3) first=it;
            if (i==7) last=it;
            Call(repeat?0xa39fb0:0xa3a040,{0,0,P(&it)});
        }
        Check(it==head);
        for (U i=8;i;--i) {
            Call(repeat?0xa3a270:0xa3a2f0,{0,0,P(&it)});
            Check(W(it+12)==i);
        }
        U out=0;
        Call(repeat?0xa39c60:0xa39860,{0,0,0,0,P(tree),P(&out)},{first,last});
        Check(out==last && tree[2]==4);
        U release=repeat?(pass?0xa36ad0:0xa39490):(pass==2?0xa383e0:pass?0xa36aa0:0xa390c0);
        Call(release,{P(tree)});
        Check(!tree[1] && !tree[2]);
    }
    console32::Text storage[4]{};
    U words[]{P(storage),P(storage),P(storage+4),P(storage)};
    console32::TempText name("modifier beyond inline storage");
    for (int i=0;i<8;++i) Call(0xa395c0,{P(words)},{words[0],P(&name),P(&name+1)});
    Check(words[1]-words[0]==8*28 && words[0]!=words[3]);
    Call(0xa38c60,{0,0,0,0,P(words)});
    Check(words[0]==words[3] && words[1]==words[3] && words[2]==P(storage+4));
}

struct Original {
    script32::State vm;
    console32::Handler handler{0,[](U,const char* line){Message(line);}};
    console32::Command probe;
    U window[16]{},events=0;
    Original() {
        HookJump(0x41f790,reinterpret_cast<void*>(Option));
        HookJump(0xbc1cc0,reinterpret_cast<void*>(Enter));
        HookJump(0xcc6540,reinterpret_cast<void*>(WindowBase));
        HookJump(0xcc9100,reinterpret_cast<void*>(WindowBase));
        Check(Call(0xa36b00,{0,0,0,0,P(window)})==P(window));
        events=W(Call(W(window[0]+24),{0,P(window)})+4);
        Check(W(events+16)==0x1577f88 && W(events+36)==0x1577fcc);
        W(0x18ca654)=P(vm.wrapper);
        for (U entry:{0x1066560,0x108aef0,0x108af20,0x108af60,0x108afa0,0x108afe0,0x108b020,
                      0x108b060,0x108b0a0,0x108b0b0,0x108b0c0}) Call(entry);
        for (const char* name:commands) {
            auto* c=console32::FindCommand(name);
            Check(c);
            std::printf("%s %s\n",c->name,c->help);
        }
        for (U item=W(0x1528298);item;item=W(item+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(W(item+4)),reinterpret_cast<char*>(W(item+8)),
                                     reinterpret_cast<char*>(W(item+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        console32::MakeCommand(probe,"probe","probe",P(reinterpret_cast<void*>(Capture)));
        handler.Add();
    }
    ~Original() {
        handler.Remove();
        console32::Destroy(probe);
        for (U entry:{0x10bc960,0x10bc930,0x10bc900,0x10bc8d0,0x10bc890,0x10bc850,0x10bc830}) Call(entry);
        Check(!W(0x18ef25c) && !W(0x18ef268));
        for (const char* name:commands) Check(!console32::FindCommand(name));
        W(0x18ca654)=0;
        Check(Call(W(window[0]+4),{0,P(window)},{0})==P(window) && !window[0]);
    }
    void Init() { Check((Call(0xa36b50)&255)==1 && vm.Top()==0); }
    void Load() { Call(0xa373e0);Check(vm.Top()==0); }
    void Run(const char* chunk) { Check(!vm.Run(chunk) && vm.Top()==0); }
    void Command(const char* cmd) {
        if (std::strcmp(cmd,"IN_BindKey Zero probe unbound")) {
            console32::ExecuteCommand(cmd);
            return;
        }
        // On the zero-code diagnostic the executable passes a string object
        // through varargs. Give its otherwise indeterminate proxy the name
        // pointer so the %s diagnostic can be exercised safely.
        console32::TempArgs args;
        for (auto* value:{"IN_BindKey","Zero","probe","unbound"}) args.Push(value);
        args.begin[1].proxy=P(args.begin[1].c_str());
        Call(0xa37d30,{},{P(&args)});
    }
    void Trace() {
        Call(0x46f8c0,{},{vm.Get(),P("trace")});
        std::printf(" <%s>\n",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
    void Query(const char* name) {
        console32::TempText s(name);
        U code=Call(0xa37790,{0,P(&s)});
        console32::Text result{};
        Call(0xa376b0,{0,code},{P(&result)});
        std::printf(" %08x:%s",code,stats32::Take(result).c_str());
    }
    void Key(Event e) {
        U raw[16]{};
        raw[7]=e.skipped;
        raw[10]=e.key;
        raw[11]=U(e.Control())|(U(e.Shift())<<8)|(U(e.Alt())<<16);
        raw[13]=e.raw;
        raw[14]=e.flags;
        disabled=e.disabled;
        W(0x18ec0c0)=e.focus==1?P(window)+4:0;
        W(0x18c98a8)=e.focus==2?P(window):0;
        if (e.type>=10) Call(W(events+8+20*(e.type-10)),{0,P(window)},{P(raw)});
        W(0x18ec0c0)=W(0x18c98a8)=0;
        std::printf(" S%u",raw[7]&255);
    }
};
} // namespace keymap
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    HookJump(0xefdfec,reinterpret_cast<void*>(console32::IgnoreExit));
    Call(0x417a30);
    Call(0x420030);
    keymap::Containers();
    int result=keymap::Run<keymap::Original>(argc>1?std::atoi(argv[1]):512);
    console32::FinishCommands();
    return result;
}
