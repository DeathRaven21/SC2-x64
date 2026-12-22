#pragma once
#include "MauiCursor.h"
#include <vector>

namespace Moho {

// One user state owns the cursor tables. Remove these bindings and release
// their native objects before closing that state or the texture resources.
class MauiCursorLua {
public:
    explicit MauiCursorLua(lua_State*,MauiCursorHost&);
    ~MauiCursorLua();
    MauiCursorLua(const MauiCursorLua&)=delete;
    MauiCursorLua& operator=(const MauiCursorLua&)=delete;

    CMauiCursor* Current() const;
    void Set(CMauiCursor*);
    static void Release(lua_State*,CMauiCursor*);
    CMauiCursor& Create(const LuaObject&,bool deviceTexture);
private:
    lua_State* mState;
    MauiCursorHost& mHost;
    std::vector<std::unique_ptr<CMauiCursor>> mObjects;
    CMauiCursor* mCurrent=nullptr;
};
} // namespace Moho
