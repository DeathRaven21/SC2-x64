#pragma once
#include "aniresource_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/EffectInstanceArchive.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace fxinstance {
using namespace gpg;
using namespace Moho;
using anires::U;
using anires::Check;

struct Script {
    ScriptState state;
    lua_State* L=state.Get();
    CEffectManagerImpl manager{nullptr};

    Script() { CScriptObject::Register(L); }
    void Bind(BinaryWriteArchive& a) { a.PreRegisterOwned(REF_MakeDynamic(&manager)); }
    void Bind(BinaryReadArchive& a) { a.PreRegister(REF_MakeDynamic(&manager)); }
    void Attach(IEffect& object,U id) {
        auto code="current={"+std::to_string(id)+"}";
        Check(!state.Run(code,"@fixture"));
        lua_getglobal(L,"current");
        Check(object.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        Check(!state.Run("__serialize_name_for_object={[current._c_object]='fx'} "
                         "__serialize_object_for_name={fx=current._c_object}","@fixture"));
    }
    void CheckTable(IEffect& object,U id,bool attached) {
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
} // namespace fxinstance
