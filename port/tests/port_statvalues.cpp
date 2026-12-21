#include "../src/moho/StatValues.h"
#include "float_fixture.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}
static lua_State* state;
static void Verify(bool ok) { if (!ok) std::abort(); }
using namespace Moho;
using U = uint32_t;
using Node = StatItem;
struct Tree { EngineStats stats; };

static Node& FloatNode(Tree& t,const char* key,bool) { return *GetFloatStat(t.stats,key); }
static Node& StringNode(Tree& t,const char* key) { return *GetStringStat(t.stats,key); }
static Node& IntegerNode(Tree& t,const char* key) { return *t.stats.GetItem(key); }
static void SetMode(Node& n,U mode) { SetStatMode(n,EPulseMode(mode)); }
static void SetText(Node& n,const char* s) { SetStatValue(n,std::string(s)); }
static void SetFloat(Node& n,float f,bool) { SetStatValue(n,f); }
static void SetInt(Node& n,int x) { SetStatValue(n,x); }
static std::string ReadText(Node& n,bool old) { return StatString(n,old); }
static int ReadInt(Node& n,bool old) { return StatInteger(n,old); }
static float ReadFloat(Node& n,bool old) { return StatFloat(n,old); }
static void Pulse(Node& n,U m) { PulseStats(n,EPulseMode(m)); }
static void ResetTree(Node& n,bool recurse) { ResetStats(n,recurse); }
static void SampleTree(Node& n,int frame) { SampleStats(n,frame); }
static void ClearHistory(Node& n) { ClearStatHistory(n); }
static void Summary(Node& n) {
    auto s=SummarizeStat(n);
    floats::Print(U(s.count!=0)); floats::Print(s);
    for (auto sample : n.mHistory) floats::Print(sample);
}
static void Report(Node& n,unsigned depth) {
    std::string text="prefix ";
    std::vector<int> widths;
    floats::Print(U(AppendStatReport(n,text,depth,widths)));
    std::printf("%s",text.c_str());
    for (auto w : widths) floats::Print(w);
}
static void CheckTable(Node& n) {
    Verify(lua_istable(state,-1));
    lua_getfield(state,-1,"Name");
    Verify(lua_isstring(state,-1) && n.mName==lua_tostring(state,-1));
    lua_pop(state,1);
    lua_getfield(state,-1,"Type");
    if (n.mType) {
        constexpr const char* names[]{"","Float","Integer","String"};
        Verify(lua_isstring(state,-1) && !std::strcmp(lua_tostring(state,-1),names[n.mType]));
    } else Verify(lua_isnil(state,-1));
    lua_pop(state,1);
    lua_getfield(state,-1,"Value");
    if (n.mType==STAT_TYPE_INT || n.mType==STAT_TYPE_FLOAT) {
        const auto expected=StatFloat(n,n.mMode==STAT_PULSE_TICK);
        Verify(lua_isnumber(state,-1) && floats::Bits(expected)==floats::Bits(lua_tonumber(state,-1)));
    } else if (n.mType==STAT_TYPE_STRING && !n.mString.empty()) {
        Verify(lua_isstring(state,-1) && n.mString==lua_tostring(state,-1));
    } else Verify(lua_isnil(state,-1));
    lua_pop(state,1);
    lua_getfield(state,-1,"Children");
    int index=0;
    for (auto* child=n.FirstChild();child;child=child->NextSibling()) {
        Verify(lua_istable(state,-1));
        lua_rawgeti(state,-1,++index);
        CheckTable(*child);
        lua_pop(state,1);
    }
    Verify(index ? int(lua_objlen(state,-1))==index : lua_isnil(state,-1));
    lua_pop(state,1);
}
static void Emit(Node& n) {
    Verify(PushStatTable(state,n) && lua_gettop(state)==2);
    CheckTable(n);
    lua_pop(state,1);
    Verify(lua_gettop(state)==1 && lua_tointeger(state,-1)==123);
    struct Sink : StatTableSink {
        void NewTable() override { std::putchar('{'); }
        void Set(const char* key,int v) override { std::printf("%s=%d ",key,v); }
        void Set(const char* key,float v) override { std::printf("%s=",key); floats::Print(v); }
        void Set(const char* key,const char* v) override { std::printf("%s=%s ",key,v); }
        void Append() override { std::putchar('}'); }
        void SetTable(const char* key) override { std::printf("}%s",key); }
    } sink;
    WriteStatTable(n,sink);
}
static void TestRanges() {
    std::vector<int> widths;
    widths.reserve(8);
    widths.resize(4,2);
    widths.insert(widths.begin()+1,2,7);
    widths.resize(5);
    const auto copy=widths;
    for (int w : copy) floats::Print(w);
    std::vector<StatSample> history{{4,0.5f},{5,2.0f}};
    history.reserve(8);
    history.insert(history.begin()+1,{8,-3.0f});
    history.insert(history.end(),{10,1.0f});
    for (auto sample : history) floats::Print(sample);
}
#include "statvalues_script.inc"
int main(int argc,char** argv) {
    TestRanges();
    state=luaL_newstate();
    Verify(state!=nullptr);
    lua_pushinteger(state,123);
    {
        Tree t;
        FloatNode(t,"test_leaf",false);
        Verify(!PushStatTable(state,*t.stats.Root()) && lua_gettop(state)==1);
        luaopen_table(state);
        lua_pop(state,1);
    }
    int result=Exercise(argc>1 ? std::atoi(argv[1]) : 2000);
    lua_close(state);
    return result;
}
