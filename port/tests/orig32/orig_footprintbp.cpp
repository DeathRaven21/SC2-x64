#include "blueprint_types.h"
#include "../footprintbp_fixture.h"
namespace footprintbp {
using namespace bptest;
struct Value { Data data; stats32::Text name; int index; };
struct Node { Node *next,*previous; Value value; };
struct List { U proxy; Node* sentinel; U count; };
static_assert(sizeof(Value)==48 && sizeof(Node)==56 && sizeof(List)==12);
static Node root{&root,&root,{}};
static List items{0,&root,0};
static U list,base;
static void __cdecl Load(U a,U obj,U,U owner) {
    auto& v=*reinterpret_cast<Value*>(obj);
    Check(v.index==-1 && !v.name.size && !v.data.spare);
    Call(Word(base+28),{},{a,obj,0,owner});
    Call(Slot(a,3),{0,a},{P(&v.name)});
    Call(Slot(a,10),{0,a},{P(&v.index)});
}
static void __cdecl SaveRecord(U a,U obj,U,U owner) {
    auto& v=*reinterpret_cast<Value*>(obj);
    Call(Word(base+20),{},{a,obj,0,owner});
    Call(Slot(a,2),{0,a},{P(&v.name)});
    Call(Slot(a,9),{0,a},{U(v.index)});
}
void Setup() {
    Register();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (U f:{0x1067ff0,0x1068010,0x1068c00,0x1068c10,0x1068c30,0x1068c50,0x1068c70}) Call(f);
    U flags=Describe(0x1536be4,4);
    U named=Describe(0x1536c08,48);
    Describe(0x1536c2c,12);
    list=Describe(0x1536c58,12);
    base=Lookup(0x15346c0);
    Call(0xb661b0);
    for (auto name:{"FPFLAG_None","FPFLAG_IgnoreStructures","IgnoreStructures","FPFLAGS_FPFLAG_None","1","0"}) {
        int value=-1;
        U ref[]{P(&value),flags};
        int ok=Call(Slot(flags,5),{0,flags},{P(ref),P(name)})&255;
        reftest::Text output;
        Call(Slot(flags,4),{0,flags},{P(&output),P(ref)});
        std::printf("%d %d %s\n",ok,value,reftest::Data(output));
    }
    Check(!Word(named+20) && !Word(named+28) && !Word(flags+20) && !Word(flags+28));
    Word(named+20)=P(reinterpret_cast<void*>(SaveRecord));
    Word(named+28)=P(reinterpret_cast<void*>(Load));
    for (U type:{list,named,Lookup(0x1536c2c)}) ReleaseType(type);
    U copy[30]{};
    Call(0x41f430,{},{P(copy)});
    copy[0]=Word(flags);
    Call(Slot(flags,9),{0,P(copy)});
    Call(Slot(flags,2),{0,P(copy)},{0});
}
void Save(FILE* f,const Item* source,unsigned count,bool direct) {
    Call(0x566d30,{},{P(&items)});
    for (unsigned i=0;i<count;++i) {
        Value value{source[i].data,{},source[i].index},copy{};
        value.name.capacity=15;
        const auto& s=source[i].name;
        Call(0x405770,{0,P(&value.name)},{P(s.c_str()),U(s.size())});
        Call(i%2 ? 0x566fe0 : 0x5671f0,{0,P(&copy),0,0,0,P(&value)});
        auto p=Call(0x566e90,{},{P(&root),P(root.previous),P(&copy)});
        Call(0x566f20,{0,P(&items)});
        root.previous->next=reinterpret_cast<Node*>(p);
        root.previous=root.previous->next;
        for (auto* v:{&value,&copy}) Call(0x566cb0,{0,0,0,0,P(v)});
    }
    Lexical(list,P(&items));
    bvser32::Writer out(f);
    if (direct) Call(Word(list+20),{},{P(&out),P(&items),1,0});
    else out.Write(list,&items);
}
void Read(FILE* f,bool direct) {
    bvser32::Reader in(f);
    if (direct) Call(Word(list+28),{},{P(&in),P(&items),1,0});
    else in.Read(list,&items);
    for (Node* p=root.next;p!=&root;p=p->next)
        Trace(p->value.data,p->value.name.c_str(),p->value.index);
}
void Finish() {
    Call(0x566d30,{},{P(&items)});
    for (U f:{0x109ef50,0x109ef20,0x109eec0,0x109ee60,0x109ee50,0x109ee30,0x109d5b0,0x109d550}) Call(f);
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return footprintbp::Run(argc,argv,"footprintbp32.tmp");
}
