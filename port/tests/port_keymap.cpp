#include "../src/moho/UIKeyMap.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/MauiControl.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ThreadDispatch.h"
#include "keymap_fixture.h"
#include <optional>
extern "C" {
#include <lua.h>
}

namespace keymap {
using namespace Moho;
struct Native : IConOutputHandler {
    Console registry;
    UIKeyMap keys{registry};
    LuaInitGroups groups;
    UIKeyMapBindings binders{groups,keys};
    ScriptState vm;
    lua_State* L=vm.Get();
    std::optional<CMauiControl> focus;
    MauiSceneTarget scene;
    const char* args[2]={"fixture","/DisableConsole"};
    CommandLine enabled{1,args},disabled{2,args};
    CConFunc probe{registry,"probe","probe",[](const ConsoleArgs& args) {
        for (auto& arg:args) std::printf(" [%s]",arg.c_str());
    }};
    Native() {
        lua_newtable(L);
        focus.emplace(LuaObject(L,-1));
        lua_settop(L,0); // Release the focus table and initial LuaRefMetatable lookup.
        for (const char* name:commands) {
            auto* c=registry.Find(name);
            Check(c && Console::Get().Find(name));
            std::printf("%s %s\n",c->Name(),c->Help());
        }
        for (auto* item=groups.user.First();item;item=item->Next())
            std::printf("%s %s %s\n",item->Name(),item->Category(),item->Help());
        groups.user.Apply(L);
        // Exercise the direct registration path in an independent VM too.
        ScriptState direct;
        keys.Register(direct.Get());
        Check(!direct.Run("IN_ClearKeyMap() IN_AddKeyMapTable({}) IN_RemoveKeyMapTable({})","@direct"));
        Check(!lua_gettop(direct.Get()));
        keys.onReturn=Return;
        AddConsoleOutputHandler(*this);
    }
    void Output(const char* s) override { Message(s); }
    void Init() { Check(keys.Initialize(L) && !lua_gettop(L)); }
    void Load() { keys.Load(L);Check(!lua_gettop(L)); }
    void Run(const char* chunk) { Check(!vm.Run(chunk,"@fixture") && !lua_gettop(L)); }
    void Command(const char* cmd) { registry.Execute(cmd); }
    void Trace() {
        lua_getglobal(L,"trace");
        std::printf(" <%s>\n",lua_tostring(L,-1));
        lua_pop(L,1);
    }
    void Query(const char* name) {
        U code=keys.Parse(name);
        std::printf(" %08x:%s",code,keys.Format(code).c_str());
    }
    void Key(Event e) {
        keys.options=e.disabled?&disabled:&enabled;
        if (e.focus==1) MAUI_SetKeyboardFocus(&*focus,false);
        if (e.focus==2) scene.AcquireKeyboardFocus(false);
        MauiKeyEvent key{EMauiEventType(e.type),int(e.key),int(e.raw),e.Shift(),e.Control(),e.Alt(),e.skipped};
        keys.HandleKey(key,e.flags);
        MAUI_SetKeyboardFocus(nullptr,true);
        scene.AbandonKeyboardFocus();
        std::printf(" S%u",U(key.skipped));
    }
};
} // namespace keymap
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return keymap::Run<keymap::Native>(argc>1?std::atoi(argv[1]):512);
}
