#include "lua_stack.h"
#include "statvalues.h"
#include "classic_locale.h"
#include <vector>

using namespace luastack32;
using stats32::Text;
using Arguments=stats32::Vector<Text>;
static U getArg,hasArg;
static std::vector<std::string> table;
static void __cdecl Log(const char* name,...) { std::printf("log[%s] ",name); }
static void __cdecl NewTable(Stack* s,int count,int hash) {
    if (count<0 || hash) std::abort();
    table.clear();
    s->Push({5,P(&table)});
}
static void __cdecl String(Stack* s,const char* value) { s->Push(s->String(value)); }
struct Object { U wrapper; Slot slot; U next,prev; };
static void __thiscall Insert(Object* dest,int i,const Object* value) {
    if (dest->slot.tag!=5 || dest->slot.value!=P(&table) || i!=int(table.size())+1) std::abort();
    table.emplace_back(value->slot.Text());
    std::printf("%d:[%s] ",i,table.back().c_str());
}
static void Push(Arguments& args,const char* s) {
    Text t{};
    stats32::Init(t,s);
    Call(0x414940,{P(&args)},{P(&t)});
    Call(0x4034a0,{0,P(&t)});
}
static void Free(Arguments& args) {
    Call(0x40f330,{P(args.begin),0,0,0,0,P(args.end)},{0});
    std::free(args.begin);
}
static void Setup() {
    stats32::PrepareValues();
    PrepareStack();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    // Keep the LuaPlus value construction, stack dispatch and ownership.
    // Capture the creation of a table and its table.insert calls.
    HookJump(0xecfeb0,reinterpret_cast<void*>(NewTable));
    HookJump(0xecf870,reinterpret_cast<void*>(String));
    HookJump(0xecbfb0,reinterpret_cast<void*>(Insert));
    for (U entry:{0x41f9b0u,0x41fc40u}) {
        const U prev=*reinterpret_cast<U*>(0x1528288);
        U* def=reinterpret_cast<U*>(Call(entry));
        if (def[4]!=prev || def[6] || *reinterpret_cast<U*>(0x1528288)!=P(def)) std::abort();
        std::printf("%s %s %s\n",reinterpret_cast<const char*>(def[1]),
                    reinterpret_cast<const char*>(def[2]),reinterpret_cast<const char*>(def[3]));
        if (entry==0x41f9b0) getArg=def[5];
        else hasArg=def[5];
    }
    Arguments a{};
    Push(a,"old");
    Push(a,"second");
    Push(a,"third");
    if (Call(0x41fde0,{},{P(a.begin+1),P(a.end),P(a.begin)})!=P(a.begin+2) ||
        std::strcmp(a.begin[0].c_str(),"second") || std::strcmp(a.begin[1].c_str(),"third"))
        std::abort();
    U iter=0;
    Call(0x41fd70,{},{P(&a),P(&iter),P(a.begin),P(a.begin+1)});
    if (iter!=P(a.begin) || a.end-a.begin!=2 || std::strcmp(a.begin->c_str(),"third")) std::abort();
    Free(a);
}
static void Query(int argc,const char* const* argv,const char* key,unsigned n,unsigned mode) {
    *reinterpret_cast<U*>(0x16875a0)=U(argc);
    *reinterpret_cast<U*>(0x16875a4)=P(argv);
    Text joined{};
    Call(0x41f8b0,{},{P(&joined)});
    std::printf("[%s] ",stats32::Take(joined).c_str());
    Arguments out{};
    Push(out,"old");
    Push(out,"old data long enough for the heap");
    Push(out,"last");
    if (Call(0x41f790,{},{0,P(&out)})&255) std::abort();
    const U found=Call(0x41f790,{0,n},{P(key),P(&out)})&255;
    if (found!=(Call(0x41f790,{0,n},{P(key),0})&255)) std::abort();
    std::printf("%d ",int(found));
    for (auto* p=out.begin;p!=out.end;++p) std::printf("[%s]",p->c_str());
    Free(out);
    Stack s;
    s.global[0x12c/4]=P(s.state);
    s.Push(s.String(key));
    if (s.Invoke(hasArg)!=1 || s.Top()!=2 || s.Item(2).tag!=1) std::abort();
    std::printf(" %u ",s.Item(2).value);
    s.SetTop(0);
    s.Push(mode==5?Slot::Number(42):s.String(key));
    if (mode==1) s.Push({});
    if (mode==2 || mode==5) s.Push(Slot::Number(float(n)+0.75f));
    if (mode==3) s.Push(s.String(std::to_string(n).c_str()));
    if (mode==4) s.Push(s.String("invalid"));
    const int before=s.Top();
    if (s.Invoke(getArg)!=1 || s.Top()!=before+1 || s.global[0x134/4]) std::abort();
    auto result=s.Item(s.Top());
    if (result.tag==5) {
        std::printf("table%u",unsigned(table.size()));
        for (auto& v:table) std::printf("[%s]",v.c_str());
    } else if (result.tag==1) std::printf("bool%u",result.value);
    else std::abort();
}
static void Finish() {}
#include "../commandline_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return Exercise(argc>1?std::atoi(argv[1]):3000);
}
