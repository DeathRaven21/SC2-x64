#include "statvalues.h"
#include "classic_locale.h"
using namespace stats32;

struct Tree {
    Engine stats{};
    Tree() {
        Call(0x40b790,{},{P(&stats)});
        U owner[]{P(stats.Root()->mMutex),0};
        Call(0x41b1f0,{},{P(owner)});
        Call(0x41b2d0,{P(owner)});
        if (stats.Root()->mMutex[0]) std::abort();
    }
    ~Tree() { Call(0x40b8b0,{0,0,0,0,P(&stats)}); }
};
static Node& FloatNode(Tree& t,const char* key,bool alternate) { return GetFloat(t.stats,key,alternate); }
static Node& StringNode(Tree& t,const char* key) { return GetString(t.stats,key); }
static Node& IntegerNode(Tree& t,const char* key) { return *Lookup(t.stats,key); }
static std::string ReadText(Node& n,bool old) {
    Text t{};
    Call(0x41c770,{0,P(&n),U(old)},{P(&t)});
    return Take(t);
}
static int ReadInt(Node& n,bool old) { return int(Call(0x41c8c0,{0,P(&n),U(old)})); }
static float ReadFloat(Node& n,bool old) { return floats::FromBits(CallSSE(0x41c9c0,{0,P(&n),U(old)})); }
static void Pulse(Node& n,U m) { Call(0x41cac0,{0,P(&n)},{m}); }
static void ResetTree(Node& n,bool recurse) { Call(0x41cb30,{0,P(&n)},{U(recurse)}); }
static void ClearHistory(Node& n) { Call(0x41b4d0,{0,P(&n)}); }
static void Summary(Node& n) {
    U out[4]{};
    floats::Print(Call(0x41cd40,{0,0,P(&n),0,P(out+1),P(out+2)},{P(out),P(out+3)})&255);
    floats::Print(out);
    for (auto* p=n.mHistory.begin;p!=n.mHistory.end;++p) floats::Print(*p);
}
static void Report(Node& n,unsigned depth) {
    Text text{};
    Init(text,"prefix ");
    Vector<int> widths{};
    floats::Print(Call(0x41cdc0,{0,P(&n)},{P(&text),depth,P(&widths)})&255);
    std::printf("%s",Take(text).c_str());
    for (auto* p=widths.begin;p!=widths.end;++p) floats::Print(*p);
    Call(0x41b680,{0,0,0,0,P(&widths)});
}

// Observe the real field and child traversal, replacing only the LuaPlus
// runtime calls. A detached Lua object has no reference links to release.
static void __thiscall NewTable(U* t,void*,int,int) { t[0]=0; std::putchar('{'); }
static void __thiscall PutInt(void*,const char* key,int v) { std::printf("%s=%d ",key,v); }
static void __thiscall PutFloat(void*,const char* key,float v) { std::printf("%s=",key); floats::Print(v); }
static void __thiscall PutString(void*,const char* key,const char* v) { std::printf("%s=%s ",key,v); }
static void __thiscall Add(void*,void*) { std::putchar('}'); }
static void __thiscall PutTable(void*,const char* key,void*) { std::printf("}%s",key); }
static void Emit(Node& n) {
    U table[5]{};
    Call(0x41f480,{},{0,P(&n),P(table)});
}

// The report usually extends the vector at its end. Also exercise
// insertion within existing capacity and range erasure.
static void TestRanges() {
    Vector<int> widths{},copy{};
    Call(0x41b890,{P(&widths)});
    Call(0x41b850,{0,0,0,0,8,P(&widths)});
    Call(0x41d300,{4,0,P(&widths)},{2});
    int fill=7;
    Call(0x41d8a0,{2},{P(&widths),P(widths.begin+1),P(&fill)});
    Call(0x41d300,{5,0,P(&widths)},{0});
    Call(0x41b850,{0,0,0,0,5,P(&copy)});
    copy.end=reinterpret_cast<int*>(Call(0x41e150,{P(widths.end),0,P(copy.begin),0,0,P(widths.begin)}));
    for (auto* p=copy.begin;p!=copy.end;++p) floats::Print(*p);
    Call(0x41b6b0,{0,0,0,0,P(&copy)});
    Call(0x41b680,{0,0,0,0,P(&widths)});
    Sample data[8]{{4,0.5f},{5,2.0f}},a{8,-3.0f},b{10,1.0f};
    Vector<Sample> history{0,data,data+2,data+8};
    Call(0x41bb90,{0,P(&history)},{P(data+1),P(&a)});
    Call(0x41bb90,{0,P(&history)},{P(history.end),P(&b)});
    for (auto* p=history.begin;p!=history.end;++p) floats::Print(*p);
}
#include "../statvalues_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    PrepareValues(true);
    TestRanges();
    HookJump(0xecbb90,reinterpret_cast<void*>(NewTable));
    HookJump(0xecc9b0,reinterpret_cast<void*>(PutInt));
    HookJump(0xecccc0,reinterpret_cast<void*>(PutFloat));
    HookJump(0xecd080,reinterpret_cast<void*>(PutString));
    HookJump(0xecbf10,reinterpret_cast<void*>(Add));
    HookJump(0xeccea0,reinterpret_cast<void*>(PutTable));
    return Exercise(argc>1 ? std::atoi(argv[1]) : 2000);
}
