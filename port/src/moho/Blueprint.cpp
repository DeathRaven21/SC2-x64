#include "Blueprint.h"
#include "InstanceCounter.h"
#include "LuaReflect.h"
#include "LuaTable.h"
#include <cstddef>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
InstanceCounter blueprints{"class Moho::RBlueprint"};                         // 0x5488b0

struct RBlueprintTypeInfo final : gpg::RType {
    RBlueprintTypeInfo() {                                                     // 0x55b1e0
        gpg::RTYPE_Register(&typeid(RBlueprint),this,".?AVRBlueprint@Moho@@");
    }
    const char* GetName() const override { return "RBlueprint"; }              // 0x55b270
    void Init() override {                                                     // 0x55b240
        mSize=sizeof(RBlueprint);
        auto* base=gpg::RTYPE_Of<gpg::RObject>();
        AddBase({base->GetName(),base,0});                                    // 0x55b780
        auto* str=gpg::RTYPE_Of<std::string>();
        // This compiler supports offsetof on the polymorphic object. Keep
        // offsets native while retaining the original labels and edit flags.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
        mFields.push_back({"BlueprintId",str,offsetof(RBlueprint,mBlueprintId),1,"Blueprint Id"});
        mFields.push_back({"Description",str,offsetof(RBlueprint,mDescription),3,
                           "Generic type of unit (non-display name)"});
        mFields.push_back({"Source",str,offsetof(RBlueprint,mSource),1,"File this blueprint was defined in"});
        mFields.push_back({"BlueprintOrdinal",gpg::RTYPE_Of<int>(),offsetof(RBlueprint,mBlueprintOrdinal)});
#pragma clang diagnostic pop
        Finish();
    }
};
} // namespace

void BLUEPRINT_RegisterReflection() {
    static RBlueprintTypeInfo type;                                           // 0x1068810
}

RBlueprint::RBlueprint(const std::string& name,ISpec* spec)
    : mSpec(spec),mBlueprintId(name.c_str()) {
    blueprints.Update(1);
    try {
        mBlueprintOrdinal=spec->NextBlueprintOrdinal();
    } catch (...) {
        blueprints.Update(-1);
        throw;
    }
}

RBlueprint::~RBlueprint() { blueprints.Update(-1); }
int RBlueprint::InstanceCount() { return blueprints.Update(0); }

void RBlueprint::Load(LuaObject& table) {
    // The original applies successfully parsed fields even after a failed
    // field conversion. PostLoad may change values before the write-back.
    REF_FromLua(table,gpg::REF_MakeDynamic(this),true);
    PostLoad();
    REF_ToLua(gpg::REF_MakeDynamic(this),table);
}

LuaObject RBlueprint::GetLuaObject(lua_State* state) const {
    struct Restore {
        lua_State* state;
        int top;
        ~Restore() { lua_settop(state,top); }
    } restore{state,lua_gettop(state)};
    lua_pushliteral(state,"__blueprints");
    lua_rawget(state,LUA_GLOBALSINDEX);
    if (!lua_istable(state,-1)) throw LuaRuntimeError("expected __blueprints table");
    lua_rawgeti(state,-1,mBlueprintOrdinal);
    if (lua_istable(state,-1)) return LuaObject(state,-1);
    lua_pop(state,1);
    LuaObject value=mSpec->GetBlueprint(state,mBlueprintOrdinal);
    if (!value.PushArgument(state).State()) throw LuaRuntimeError("invalid blueprint Lua value");
    lua_rawseti(state,-2,mBlueprintOrdinal);
    return value;
}
} // namespace Moho
