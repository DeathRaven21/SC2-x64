#include "AiTargetLua.h"
#include "AniLuaInternal.h"
#include "Entity.h"
#include "EntityLua.h"
#include "LuaTable.h"
#include "LuaVectors.h"

namespace Moho {
int SCR_PushAiTarget(lua_State* L,const CAiTarget& target) {
    auto kind=EAiTargetType(target.mType);
    auto ref=gpg::REF_Make(&kind);
    auto text=ref.mType->GetLexical(ref);
    lua_createtable(L,0,2);
    lua_pushstring(L,text.c_str());
    lua_setfield(L,-2,"Type");
    if (kind==AITARGET_Ground) {
        SCR_VectorObject(L,target.Position(false)).PushArgument(L);
        lua_setfield(L,-2,"Position");
    } else if (kind==AITARGET_Entity) {
        auto* entity=target.mEntity.Get();
        if (entity && entity->Table().PushArgument(L).State())
            lua_setfield(L,-2,"Entity");
    }
    return 1;
}

CAiTarget SCR_ReadAiTarget(lua_State* L,int index) {
    LuaObject table(L,index);
    if (!LuaIsTable(table)) throw LuaRuntimeError("Attempt to index non-table value");
    auto kind=AITARGET_None;
    auto ref=gpg::REF_Make(&kind);
    auto type=LuaRawField(table,"Type");
    if (type.PushArgument(L).State()) {
        if (const auto* text=lua_tostring(L,-1)) ref.mType->SetLexical(ref,text);
        lua_pop(L,1);
    }
    if (kind==AITARGET_Ground) return CAiTarget(SCR_ReadVector3(LuaRawField(table,"Position")));
    if (kind==AITARGET_Entity) {
        LuaRawField(table,"Entity").PushArgument(L);
        auto* entity=Entity::Require(L,-1);
        lua_pop(L,1);
        return CAiTarget(entity);
    }
    return {};
}

namespace {
int MakeTarget(lua_State* L) {                                                // 0x6a1930
    if (auto* entity=OptionalEntity(L,1)) return SCR_PushAiTarget(L,CAiTarget(entity));
    if (lua_istable(L,1)) return SCR_PushAiTarget(L,CAiTarget(SCR_ReadVector3(LuaObject(L,1))));
    return SCR_PushAiTarget(L,{});
}
}

AiTargetLuaBindings::AiTargetLuaBindings(LuaInitGroups& groups)
    : mTarget(groups.core,{"AITarget","Create a target object",ani_lua::Invoke<MakeTarget>}) {
    TARGET_RegisterReflection();
}
} // namespace Moho
