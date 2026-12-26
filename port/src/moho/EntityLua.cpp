#include "EntityLua.h"
#include "AniSkel.h"
#include "Entity.h"
#include "CollisionBeam.h"
#include "ScmResource.h"
#include "ScriptObjectCast.h"

namespace Moho {
LuaMetatableFactory& EntityMethods() {                                        // 0x6812e0, 0x106f500
    static LuaMetatableFactory factory{LuaSaveSlot::Entity};
    return factory;
}

Entity* OptionalEntity(lua_State* L,int index) {                              // 0x6a1f60
    auto* object=CScriptObject::Find(L,index);
    if (!object) return nullptr;
    auto ref=gpg::REF_UpcastStatic(gpg::REF_MakeDynamic(object),gpg::RTYPE_Of<Entity>());
    return static_cast<Entity*>(ref.mObj);
}

Entity* Entity::Require(lua_State* state,int index) {                          // 0x6650d0
    return RequireScriptObject<Entity>(state,index);
}

int Entity::BoneCount() const {                                                // 0x75e760
    if (dynamic_cast<const CollisionBeam*>(this)) return 3;                   // 0x758430
    const auto& mesh=mVariable.mScmResource;
    return mesh && mesh->Skeleton() ? int(mesh->Skeleton()->Bones().size()) : 0;
}
} // namespace Moho
