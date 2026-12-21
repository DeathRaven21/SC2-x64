#include "ScrWatch.h"
#include "Disk.h"
#include "LuaTable.h"
#include "ScrPause.h"
extern "C" {
#include <lua.h>
}

namespace Moho {

void SCR_CallStack(const ScrPauseQueue& paused,std::vector<ScrActivation>& out,
                   CVirtualFileSystem* fileSystem) {
    out.clear();
    paused.Inspect([&](ScrPausedState thread) {
        auto* state=thread.state;
        lua_Debug frame{};
        for (int level=0;lua_getstack(state,level,&frame);++level) {
            if (!lua_getinfo(state,"lnS",&frame)) continue;
            const char* source=frame.source?frame.source:"";
            if (*source=='@') ++source;
            if (!fileSystem) fileSystem=DISK_GetFileSystem();
            out.emplace_back(fileSystem?fileSystem->ToVirtual(source):source,
                             frame.name?frame.name:"",frame.currentline);
        }
    });
}

void SCR_Locals(const ScrPauseQueue& paused,int level,std::vector<ScrWatch>& out) {
    out.clear();
    paused.Inspect([&](ScrPausedState thread) {
        auto* state=thread.state;
        lua_Debug frame{};
        if (level<0 || !lua_getstack(state,level,&frame)) return;
        // LuaPlus leaves each local on the stack. Bound the top frame at
        // entry so those copies cannot themselves become new temporaries.
        const int extent=lua_gettop(state);
        for (int i=1;level!=0 || i<=extent;++i) {
            if (!lua_checkstack(state,6)) return;
            const char* name=lua_getlocal(state,&frame,i);
            if (!name) break;
            out.emplace_back(name,LuaObject(state,-1));
        }
        if (!lua_checkstack(state,6) || !lua_getinfo(state,"f",&frame)) return;
        if (lua_isfunction(state,-1)) {
            for (int i=1;;++i) {
                const char* name=lua_getupvalue(state,-1,i);
                if (!name) break;
                out.emplace_back(name,LuaObject(state,-1));
                lua_pop(state,1);
            }
        }
        lua_pop(state,1);
    });
}

void SCR_Globals(const ScrPauseQueue& paused,std::vector<ScrWatch>& out) {
    out.clear();
    paused.Inspect([&](ScrPausedState thread) {
        LuaObject globals(thread.state,LUA_GLOBALSINDEX);
        if (LuaIsNil(globals)) return;
        for (LuaTableIterator it(globals);it;++it) {
            auto* state=it.Key().State();
            if (!it.Key().Push()) continue;
            const char* name=lua_tostring(state,-1);
            if (name) out.emplace_back(name,it.Value());
            lua_pop(state,1);
        }
    });
}

} // namespace Moho
