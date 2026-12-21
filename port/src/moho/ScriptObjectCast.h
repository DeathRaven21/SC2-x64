#pragma once
#include "ScriptObject.h"

namespace Moho {
template<class T> T* RequireScriptObject(lua_State* L,int index,bool allowDestroyed=false) {
    bool found=false;
    auto* object=CScriptObject::Find(L,index,&found);
    if (!found) throw LuaRuntimeError("Expected a game object. (Did you call with '.' instead of ':'?)");
    if (!object && allowDestroyed) return nullptr;
    if (!object) throw LuaRuntimeError("Game object has been destroyed");
    auto ref=gpg::REF_UpcastStatic(gpg::REF_MakeDynamic(object),gpg::RTYPE_Of<T>());
    if (!ref.mObj) throw LuaRuntimeError("Incorrect type of game object.  (Did you call with '.' instead of ':'?)");
    return static_cast<T*>(ref.mObj);
}
} // namespace Moho
