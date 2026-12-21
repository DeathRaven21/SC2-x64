#include "../src/moho/ScrWatch.h"
#include "../src/moho/ScrPause.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Disk.h"
#include "scr_watch_fixture.h"
extern "C" {
#include <lua.h>
}

namespace scrwatch {
using namespace Moho;
struct FileSystem final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override {}
    void AddSearchPath(const char*,const std::string&,bool,const char*) override {}
    std::string Resolve(const char*,DiskFileInfo*) override { return {}; }
    std::string ToVirtual(const char* path) override { return scrwatch::Resolve(path); }
    bool GetInfo(const char*,DiskFileInfo*) override { return false; }
    Values List(const char*,const char*,bool) override { return {}; }
    Values ListDirectories(const char*) override { return {}; }
};
static void Inspect();
struct Host final : ScrPauseHost {
    int NewEventType() override { return 10000; }
    void Post(const ScrPauseEvent&) override {}
    U ThreadId() override { return 70; }
    Handle CreateEventHandle() override { return 101; }
    void CloseEventHandle(Handle) override {}
    bool Wait(Handle,U) override { Inspect(); return true; }
    void Signal(Handle) override {}
    bool Pending() override { return false; }
    void Dispatch() override {}
    bool ProcessIdle() override { return false; }
};
static FileSystem fs;
static Host host;
static ScrPauseQueue paused(host,50);
static std::unique_ptr<ScriptState> script;
static std::vector<ScrActivation> stack;
static std::vector<ScrWatch> watch;
static std::string Format(const LuaObject& value) {
    auto* L=value.State();
    Check(value.Push());
    std::string s;
    switch (lua_type(L,-1)) {
        case LUA_TNIL: s="nil"; break;
        case LUA_TBOOLEAN: s=lua_toboolean(L,-1)?"true":"false"; break;
        case LUA_TSTRING: case LUA_TNUMBER: s=lua_tostring(L,-1); break;
        case LUA_TTABLE: s="table"; break;
        case LUA_TFUNCTION: s="function"; break;
        default: s="?";
    }
    lua_pop(L,1);
    return s;
}
static void ValuesAt(int level,bool globals=false) {
    auto* L=script->Get();
    int top=lua_gettop(L);
    if (globals) SCR_Globals(paused,watch);
    else SCR_Locals(paused,level,watch);
    Values values;
    for (const auto& w:watch)
        if (Keep(w.mName,globals)) values.push_back(w.mName+'='+Format(w.mValue));
    Show(values,globals,lua_gettop(L)-top);
    lua_settop(L,top);
}
static void Inspect() {
    auto* L=script->Get();
    if (lua_gettop(L)==2) {
        // Native-only guard. A current frame can see newly pushed local
        // copies as more temporaries, so the original would not stop.
        SCR_Locals(paused,0,watch);
        Check(watch.size()==2 && Format(watch[0].mValue)=="37" &&
              Format(watch[1].mValue)=="test" && lua_gettop(L)==4);
        lua_settop(L,2);
        SCR_Globals(paused,watch);
        Check(lua_gettop(L)==2);
        paused.Resume();
        return;
    }
    ++calls;
    SCR_CallStack(paused,stack,&fs);
    for (const auto& f:stack) ShowFrame(f.mSource,f.mName,f.mLine);
    ValuesAt(0);
    ValuesAt(1);
    ValuesAt(2);
    ValuesAt(99);
    ValuesAt(-1);
    ValuesAt(0,true);
    paused.Resume();
}
static int Trace(lua_State* L) {
    paused.Pause(L,L,0,"fixture",1);
    return 0;
}
static void Start() {
    script=std::make_unique<ScriptState>();
    lua_register(script->Get(),"Trace",Trace);
}
static void Execute(const char* text,const char* name) {
    Check(!script->Run(text,name));
    Check(!lua_gettop(script->Get()));
}
static void Finish() {
    Execute("_G[{}]=1 Trace(37,'test')","@bounded");
    SCR_CallStack(paused,stack,&fs);
    SCR_Locals(paused,0,watch);
    SCR_Globals(paused,watch);
    Check(stack.empty() && watch.empty());
    script.reset();
}
} // namespace scrwatch
int main(int argc,char** argv) {
    return scrwatch::Run(argc>1?unsigned(std::atoi(argv[1])):256);
}
