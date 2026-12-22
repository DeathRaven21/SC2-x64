#pragma once
#include "MauiControl.h"
#include <memory>
#include <utility>

namespace Moho {
class LuaMetatableFactory;
// Each UI state keeps native controls alive through their OnDestroy
// callbacks. Release the deferred controls when the frame is finished.
class MauiControlLua {
public:
    explicit MauiControlLua(lua_State*);
    ~MauiControlLua();
    MauiControlLua(const MauiControlLua&)=delete;
    MauiControlLua& operator=(const MauiControlLua&)=delete;
    static MauiControlLua& Get(lua_State*);
    static LuaMetatableFactory& Factory();

    template<class T,class... Args> T& Create(Args&&... args) {
        auto control=std::make_unique<T>(std::forward<Args>(args)...);
        auto& result=*control;
        mObjects.emplace_back(std::move(control));
        return result;
    }
    void Collect();
private:
    lua_State* mState;
    std::vector<std::unique_ptr<CMauiControl>> mObjects;
};
} // namespace Moho
