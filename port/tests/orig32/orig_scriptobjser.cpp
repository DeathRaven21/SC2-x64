#include "script_state.h"
#include "bvser.h"
#include "taskcounts.h"
#include "../scriptobjser_fixture.h"

namespace scriptobjser {
using namespace bvser32;
static U type,ptr,binding;
struct Original {
    script32::State state;
    U L=state.Get();
    U root[2]{P(state.wrapper),Lookup(0x1530854)};
    U empty[13]{},live[13]{};

    Original() {
        Call(Slot(binding,0),{0,binding},{P(state.wrapper)});
        Call(0x4fb060,{},{P(empty)});
        Call(0x4fb060,{},{P(live)});
    }
    ~Original() {
        Call(0x4fb400,{},{P(live)});
        Call(0x4fb400,{},{P(empty)});
    }
    void Run(const std::string& code) {
        if (!state.Run(code.c_str()) && !state.Top()) return;
        auto* msg=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        std::fprintf(stderr,"scriptobjser: %s\n",msg?msg:"top");
        std::abort();
    }
    void Attach() {
        U table[5]{};
        Call(0x46f8c0,{},{L,P("current")});
        Call(0x46f450,{0,P(table)},{P(state.wrapper),U(-1)});
        Call(0x4fb3a0,{P(table),P(live)});
        Call(0x41f710,{0,P(table)});
        Call(0x426690,{},{L,U(state.Top())});
    }
    void Pointer(bool present) {
        U iface=Call(Slot(ptr,6),{0,ptr});
        Check(iface && iface==Call(Slot(ptr,7),{0,ptr}));
        U target=present ? P(live) : 0;
        U ref[2]{},obj[2]{},elem[2]{};
        Call(0x4fc730,{P(&target),0,0,0,P(ref)});
        Call(0x4fd1c0,{target,0,0,0,P(obj)});
        Check(ref[0]==P(&target) && ref[1]==ptr && obj[0]==target && obj[1]==type);
        Call(Slot(iface,0),{0,iface},{P(elem),P(&target),0});
        Check(elem[0]==target && elem[1]==type);
        Check(Call(Slot(iface,1),{0,iface},{P(&target)})==U(present));
        struct String { U proxy; union {char small[16]; char* heap;}; U size,cap; } text{};
        Call(Slot(ptr,4),{0,ptr},{P(&text),P(ref)});
        CheckText(std::string(text.cap<16 ? text.small : text.heap,text.size),target);
        Call(0x4034a0,{0,P(&text)});
        U tracked[]{target,type,0,0,1},copy=P(empty);
        Call(Slot(iface,3),{0,iface},{P(&copy),P(tracked)});
        Check(copy==target);
        U out[2]{};
        Call(Word(ptr+0x48),{},{P(out)});
        Check(out[0] && out[1]==ptr);
        Call(Word(ptr+0x50),{},{out[0]});
        Call(Word(ptr+0x4c),{},{P(out),P(ref)});
        Check(out[0]!=P(&target) && out[1]==ptr && Word(out[0])==target);
        Call(Word(ptr+0x50),{},{out[0]});
        Call(Word(ptr+0x54),{},{P(out),P(&copy)});
        Check(out[0]==P(&copy) && out[1]==ptr && copy==target);
    }
    void Save(FILE* f) {
        Writer a(f);
        Call(0xb67050,{P(root),0,0,0,0,P(&a)});
        a.Write(type,empty);
        a.Write(type,live);
        Call(0x4fc690,{P(&a),P(empty)});
        Call(0x4fd280,{0,0,0,0,0,P(&a)},{P(empty+3),0});
        Call(0x4fd4a0,{},{P(&a),P(empty+8),0});
        Check(!state.Top());
    }
    void Load(FILE* f) {
        Reader a(f);
        Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(root)});
        a.Read(type,empty);
        a.Read(type,live);
        Call(0x4fc680,{P(empty)},{P(&a)});
        Call(0x4fd240,{P(&a)},{P(empty+3),0});
        Call(0x4fd470,{0,0,0,0,P(&a)},{P(empty+8),0});
        Check(!empty[3] && !empty[8] && live[3]==root[0] && live[8]==root[0]);
        Call(0xecf870,{},{L,P("current")});
        Call(0x4267e0,{0,P(live+8)});
        Call(0x4709a0,{},{L,U(-10002)});
        Check(!state.Top());
    }
};
static void Setup() {
    taskcounts32::Prepare();
    Redirect();
    for (U fn:{0xb5ec70,0xb5edb0,0x10985e0,0x10657f0,0x1065810,0x1065850,0x1065870,0x10658a0,
               0x10658e0,0x1065920,0x1065940,0x1065970,0x10659b0,0x1065c60,0x1065e00,0x1065e20,
               0x1065e60,0x1065e90,0x1065ed0,0x1066240}) Call(fn);
    Check(Call(0x4fbcc0)==0x18cde44);
    Call(0x4fbcf0);
    Check(Call(0x4fbf90)==0x18cde44);
    Call(0x4fbd20);
    for (U fn:{0x1066260,0x10662a0,0x10662b0,0xb661b0}) Call(fn);
    binding=Word(0x1528288);
    type=Lookup(0x15310f0);
    ptr=Call(0x4fc870);
    Check(Word(type+0x14)==0x4fbcb0 && Word(type+0x1c)==0x4fbca0);
    U layout[26]{};
    for (U fn:{0x4fcd60,0x4fcda0,0x4fcdb0}) Call(fn,{P(layout)});
    for (int i=18;i<23;++i) Check(layout[i]==Word(ptr+4*i));
    for (U fn:{0x4fafb0,0x4fcd00}) {
        Call(fn,{0,P(layout)},{0});
        Check(layout[0]==0x131f4a4);
    }
    for (U fn:{0x4fb010,0x4fc8f0}) Call(fn,{0,0,0,0,P(layout)});
}
} // namespace scriptobjser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scriptobjser::Setup();
    int code=scriptobjser::Run<scriptobjser::Original>(argc>1 ? std::atoi(argv[1]) : 256,"scriptobjser32.tmp");
    for (uint32_t fn:{0x109bc10,0x109bca0,0x109bc40,0x109bbb0}) Call(fn);
    return code;
}
