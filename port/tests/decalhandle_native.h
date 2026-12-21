#pragma once
#include "decalinfo_native.h"
#include "blueprint_types.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/DecalHandleArchive.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace decalinfo {
using namespace gpg;
struct Script {
    ScriptState state;
    lua_State* L=state.Get();

    Script() { CScriptObject::Register(L); }
    void Attach(CDecalHandle& object,U id) {
        auto code="current={"+std::to_string(id)+"}";
        Check(!state.Run(code,"@fixture"));
        lua_getglobal(L,"current");
        Check(object.Attach(LuaObject(L,-1)));
        lua_settop(L,0); // The first holder metatable lookup can leave a registry miss.
        Check(!state.Run("__serialize_name_for_object={[current._c_object]='decal'} "
                         "__serialize_object_for_name={decal=current._c_object}","@fixture"));
    }
    void CheckTable(CDecalHandle& object,U id,bool attached) {
        if (!attached) {
            Check(!object.Table().State() && !object.Holder().State());
            return;
        }
        Check(object.Holder().Push() && CScriptObject::Find(L,-1)==&object);
        lua_pop(L,1);
        Check(object.Table().Push() && CScriptObject::Find(L,-1)==&object);
        lua_rawgeti(L,-1,1);
        Check(lua_tonumber(L,-1)==id);
        lua_pop(L,2);
    }
};
} // namespace decalinfo
