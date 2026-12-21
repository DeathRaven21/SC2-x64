#include "perflog.h"
#include "lua_stack.h"
#include "classic_locale.h"
using namespace perf32;
using luastack32::Stack;
using luastack32::Slot;
static U beginEntry,endEntry;

static void __cdecl Message(const char* title,const char* text) { std::printf("[%s] %s",title,text); }
static void __thiscall Exit(void*) { perf::Print("exit"); }
static void Setup() {
    Prepare();
    luastack32::PrepareStack();
    HookJump(0x523860,reinterpret_cast<void*>(Message));
    static U vtable[18]{};
    static U instance=P(vtable);
    vtable[17]=P(reinterpret_cast<void*>(Exit));
    *reinterpret_cast<U*>(0x157841c)=P(&instance);
    for (U entry:{0x41a3e0u,0x41a540u}) {
        const U prev=*reinterpret_cast<U*>(0x1528288);
        U* def=reinterpret_cast<U*>(Call(entry));
        if (def[4]!=prev || def[6] || *reinterpret_cast<U*>(0x1528288)!=P(def)) std::abort();
        const char* help=reinterpret_cast<const char*>(Call(0x41b120,{P(def)}));
        std::printf("%s %s %s\n",reinterpret_cast<const char*>(def[1]),reinterpret_cast<const char*>(def[2]),help);
        if (entry==0x41a3e0) beginEntry=def[5];
        else endEntry=def[5];
    }
}
static void Probe(float n) {
    Stack s;
    s.Upvalue(1,Slot::Number(n));
    s.Push({});
    s.Push(Slot::Boolean(false));
    s.Push(Slot::Boolean(true));
    s.Push(Slot::Number(n));
    s.Push(s.String("str"));
    U state=P(s.state),wrapper=P(s.wrapper);
    if (Call(0x41b170,{},{state})!=wrapper || Call(0x41b0d0,{0,wrapper})!=state ||
        Call(0x41af50,{},{state})!=state+0x20 || Call(0x41af70,{},{state})!=state+0x24 ||
        Call(0x41af60,{},{P(s.closure),1})!=P(s.closure+5)) std::abort();
    U guard[2]{};
    Call(0x41f690,{0,P(guard)},{state});
    if (guard[0]!=state || guard[1]!=Call(0x41f680,{},{state})) std::abort();
    for (int index:{0,1,2,3,4,5,-1,-2,-3,-4,-5,6,-6,-10000,-10001,-10002,-10003}) {
        U ref[2]{wrapper,U(index)},bad{};
        if (Call(0x41f6c0,{0,P(ref)})!=state) std::abort();
        const U p=Call(0x41af80,{},{state,U(index),P(&bad)});
        const U nil=Call(0x41ae60,{},{state,U(index)});
        const U b=Call(0x41adc0,{},{state,U(index)});
        if ((Call(0x41ae90,{P(ref)})&255)!=nil || (Call(0x41ae00,{P(ref)})&255)!=b) std::abort();
        const char* text=nullptr;
        if (!bad) {
            text=reinterpret_cast<const char*>(Call(0x41b0e0,{P(ref)}));
            if (text && reinterpret_cast<const Slot*>(p)->Text()!=text) std::abort();
        }
        std::printf("%d%d%d:%s ",int(!bad),int(nil),int(b),text?text:"-");
    }
    s.SetTop(9);
    if (s.Item(8).tag) std::abort();
    s.SetTop(-4);
    std::printf("%d %d ",guard[1],s.Top());
    struct Ref { U wrapper; Slot value; Ref *next,*prev; };
    Ref r1{wrapper,s.Item(1),nullptr,nullptr};
    Ref r2{wrapper,s.Item(2),&r1,nullptr};
    Ref r3{wrapper,s.Item(4),&r2,nullptr};
    r2.prev=&r3; r1.prev=&r2;
    s.global[0x134/4]=P(&r3);
    s.SetTop(0);
    Call(0x41f6d0,{0,P(&r2)});
    Call(0x41f6d0,{0,P(&r2)});
    if (r2.wrapper || r3.next!=&r1 || r1.prev!=&r3 || r1.value.tag) std::abort();
    std::printf("%s ",r3.value.Text());
    Call(0x41f710,{0,P(&r3)});
    if (r1.prev || r3.wrapper || s.global[0x134/4]!=P(&r1)) std::abort();
    Call(0x41f6d0,{0,P(&r1)});
    if (s.global[0x134/4]) std::abort();
    Call(0x41f6b0,{0,P(guard)});
}
static void Numbers(float value,const char* text,U length) {
    Stack s;
    s.Push(Slot::Number(value));
    s.Push(s.String(text,length));
    Slot boolean{};
    Call(0x41fe60,{},{0,P(&boolean)});
    Call(0x41ff10,{},{P(s.state),P(&boolean)});
    U ref[2]{};
    Call(0x41fed0,{P(ref),0,P(s.wrapper)},{1});
    if (ref[0]!=P(s.wrapper) || ref[1]!=4) std::abort();
    U object[]{P(s.wrapper),s.Item(1).tag,s.Item(1).value,0,0};
    Call(0x41ff50,{P(ref),0,P(s.wrapper)},{P(object)});
    U top[2]{};
    Call(0x41feb0,{0,P(s.wrapper)},{P(top)});
    if (top[0]!=ref[0] || top[1]!=ref[1] || ref[1]!=5) std::abort();
    for (U i=0;i<=6;++i) {
        ref[1]=i;
        floats::Print(float(CallF(0x41ff90,{},{P(s.state),i})));
        floats::Print(Call(0x41ffc0,{P(ref)}));
    }
    Call(0x41fe80,{},{P(s.state),1});
    if (s.Top()!=6 || s.Item(6).tag!=1 || s.Item(6).value!=1) std::abort();
}
static void Begin(Tree&,const char* name,float number) {
    Stack s;
    s.Push(name?s.String(name):Slot::Number(number));
    if (s.Invoke(beginEntry)) std::abort();
}
static void Record(Tree& t,float n) {
    SetFloat(GetFloat(t.stats,"Frame_Time"),n);
    Call(0x419560,{0,0,0,0,P(&t.stats)});
}
static void End(Tree&,U mode) {
    Stack s;
    if (mode==1) s.Push({});
    if (mode==2 || mode==3 || mode==6) s.Push(Slot::Boolean(mode==3));
    if (mode==4) s.Push(Slot::Number(0));
    if (mode==5) s.Push(s.String(""));
    if (mode==6) s.Push(Slot::Boolean(true));
    if (s.Invoke(endEntry) || s.Top()!=1) std::abort();
}
static void Finish() {}
#include "../perflua_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return Exercise(argc>1?std::atoi(argv[1]):1000);
}
