#include "perflog_fixture.h"
#include "../src/moho/PerformanceLua.h"
#include "gpg/MemBufferStream.h"
#include "gpg/LuaChunk.h"
using namespace Moho;
using U=uint32_t;
struct Tree { EngineStats stats; };

static std::unique_ptr<gpg::Stream> Open(const char* path) {
    struct Capture final : gpg::MemBufferStream {
        Capture() : MemBufferStream(128) {}
        ~Capture() override { perf::output.assign(mWriteStart,mWritePos); }
    };
    perf::filename=path;
    perf::output.clear();
    return std::make_unique<Capture>();
}
static void Message(const char* title,const char* text) { std::printf("[%s] %s",title,text); }
static void Exit() { perf::Print("exit"); }
static PerformanceLua host{nullptr,{perf::Now,Open},Message,Exit};
static lua_State* L;

static int Observe(lua_State* state) {
    LuaStack s(state);
    for (int index:{0,1,2,3,4,5,-1,-2,-3,-4,-5,6,-6,-10000,-10001,-10002,-10003}) {
        const auto a=s[index];
        const bool b=a.ToBoolean();
        const bool nil=a.IsNil();
        const char* text=a.ToString();
        std::printf("%d%d%d:%s ",int(a.IsPresent()),int(nil),int(b),text?text:"-");
        if (text && lua_type(state,index)!=LUA_TSTRING) std::abort();
    }
    if (s[-10004].IsPresent() || s.SetTop(-8)) std::abort();
    if (!s.SetTop(9) || !s[8].IsNil() || !s.SetTop(-4)) std::abort();
    std::printf("%d %d ",s.InitialTop(),s.Top());
    LuaReference r1(state,1),r2(state,2),r3(state,4);
    s.SetTop(0);
    r2.Release();
    r2.Release();
    if (r2.Push() || !r3.Push() || !r1.Push() || !lua_isnil(state,-1) || !lua_isstring(state,-2)) std::abort();
    std::printf("%s ",lua_tostring(state,-2));
    return 0;
}
static void Probe(float n) {
    lua_pushnumber(L,n);
    lua_pushcclosure(L,Observe,1);
    lua_pushnil(L);
    lua_pushboolean(L,0);
    lua_pushboolean(L,1);
    lua_pushnumber(L,n);
    lua_pushstring(L,"str");
    if (lua_pcall(L,5,0,0) || lua_gettop(L)) std::abort();
}
static void Numbers(float value,const char* text,U length) {
    LuaStack s(L);
    lua_pushnumber(L,value);
    lua_pushlstring(L,text,length);
    LuaReference ref(L,1);
    if (s.PushBoolean(false).ToBoolean() || !s.PushBoolean(true).ToBoolean() ||
        !s.PushReference(ref).IsPresent() || s.TopArgument().ToNumber()!=value) std::abort();
    for (int i=0;i<=6;++i) {
        floats::Print(s[i].ToNumber());
        floats::Print(s[i].ToInteger());
    }
    s.SetTop(0);
}
static void Setup() {
    L=luaL_newstate();
    if (!L) std::abort();
    host.Register(L);
    for (const auto& x:PerformanceLua::bindings) std::printf("%s <global> %s\n",x.name,x.Help());
    // Missing or non-string arguments have no defined x86 result.
    Tree tree;
    host.stats=&tree.stats;
    for (const char* source:{"BeginLoggingStats()","BeginLoggingStats(false)"}) {
        if (gpg::LoadLuaChunk(L,source,"begin") || lua_pcall(L,0,0,0) ||
            !tree.stats.mLogging || tree.stats.mLogName!="stats.log") std::abort();
    }
    if (LuaArgument(L,LUA_ENVIRONINDEX).IsPresent() || LuaArgument(L,lua_upvalueindex(1)).IsPresent())
        std::abort();
    host.stats=nullptr;
}
static void Begin(Tree& t,const char* name,float number) {
    host.stats=&t.stats;
    lua_getglobal(L,"BeginLoggingStats");
    if (name) lua_pushstring(L,name);
    else lua_pushnumber(L,number);
    if (lua_pcall(L,1,LUA_MULTRET,0) || lua_gettop(L)) std::abort();
}
static void Record(Tree& t,float n) {
    SetStatValue(*GetFloatStat(t.stats,"Frame_Time"),n);
    LogStatFrame(t.stats);
}
static void End(Tree&,U mode) {
    lua_getglobal(L,"EndLoggingStats");
    if (mode==1) lua_pushnil(L);
    if (mode==2 || mode==3 || mode==6) lua_pushboolean(L,mode==3);
    if (mode==4) lua_pushnumber(L,0);
    if (mode==5) lua_pushstring(L,"");
    if (mode==6) lua_pushboolean(L,1);
    if (lua_pcall(L,lua_gettop(L)-1,LUA_MULTRET,0) || lua_gettop(L)) std::abort();
}
static void Finish() { lua_close(L); }
#include "perflua_script.inc"
int main(int argc,char** argv) { return Exercise(argc>1?std::atoi(argv[1]):1000); }
