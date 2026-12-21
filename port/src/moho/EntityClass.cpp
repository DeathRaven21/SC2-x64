#include "EntityClass.h"
#include "EntityLua.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "ProjectileBlueprint.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
LuaMetatableFactory& UnitMethods() {
    static LuaMetatableFactory factory;                                        // 0x6acd40, 0x1070280
    return factory;
}
LuaMetatableFactory& ProjectileMethods() {
    static LuaMetatableFactory factory;                                        // 0x768800, 0x1078270
    return factory;
}
LuaMetatableFactory& PropMethods() {
    static LuaMetatableFactory factory;                                        // 0x768820, 0x1078290
    return factory;
}

namespace {
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};
LuaObject Import(lua_State* L,const char* path) {
    Stack restore{L};
    auto result=LuaImport(L,path);
    if (result.Push() && lua_istable(L,-1)) return LuaObject(L,-1);
    return {};
}
} // namespace

LuaObject EntityPrototype(lua_State* L,const REntityBlueprint& bp) {
    if (!L) return {};
    const char *fallbackPath,*fallbackName;
    LuaObject methods;
    if (dynamic_cast<const RUnitBlueprint*>(&bp)) {
        fallbackPath="/lua/sim/unit.lua";
        fallbackName="Unit";
        methods=UnitMethods().Get(L);                                         // 0x766600
    } else if (dynamic_cast<const RProjectileBlueprint*>(&bp)) {
        fallbackPath="/lua/sim/projectile.lua";
        fallbackName="Projectile";
        methods=ProjectileMethods().Get(L);                                   // 0x766660
    } else if (dynamic_cast<const RPropBlueprint*>(&bp)) {                    // 0x766680
        fallbackPath="/lua/sim/prop.lua";
        fallbackName="Prop";
        methods=PropMethods().Get(L);                                         // 0x7666c0
    } else {
        gpg::LOG_Printf("Can't tell the type of blueprint id '%s'.  No scripts for you -- one year.",
                        bp.mBlueprintId.c_str());
        return EntityMethods().Get(L);                                        // 0x7666e0
    }

    auto path=bp.mScriptModule;
    if (path.empty()) {
        // The last underscore in the full source path is significant, even
        // in a directory name. The first byte is discarded unconditionally.
        const auto& source=bp.mSource;
        auto last=source.rfind('_');
        path="/"+(source.empty() ? std::string() : source.substr(1,last-1))+"_script.lua";
    }
    auto* name=bp.mScriptClass.empty() ? "TypeClass":bp.mScriptClass.c_str();
    if (LuaResourceExists(path.c_str())) {
        auto module=Import(L,path.c_str());
        if (module.State()) {
            auto cls=LuaRawField(module,name);
            if (!LuaIsNil(cls)) return cls;
            gpg::LOG_Printf("Script module '%s' exists but doesn't define '%s'.\n"
                            "Falling back to '%s' in module '%s'.",
                            path.c_str(),name,fallbackName,fallbackPath);
        } else {
            gpg::LOG_Printf("Problems loading module '%s'.  Falling back to '%s' in '%s'.",
                            path.c_str(),fallbackName,fallbackPath);
        }
    }
    if (!LuaResourceExists(fallbackPath)) {
        gpg::LOG_Printf("Can't find module '%s'.  No scripts for you -- one year.",fallbackPath);
        return methods;
    }
    auto module=Import(L,fallbackPath);
    if (module.State()) {
        auto cls=LuaRawField(module,fallbackName);
        if (!LuaIsNil(cls)) return cls;
        gpg::LOG_Printf("Script module '%s' exists but doesn't define '%s'.\n"
                        "No scripts for you -- one year.",fallbackPath,fallbackName);
    } else {
        gpg::LOG_Printf("Problems loading module '%s'.  No scripts for you -- one year.",fallbackPath);
    }
    return methods;
}
} // namespace Moho
