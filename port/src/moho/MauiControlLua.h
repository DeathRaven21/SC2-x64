#pragma once
#include "MauiControl.h"
#include <memory>
#include <utility>

namespace Moho {
class LuaMetatableFactory;
class AppWindowServices;
// Each UI state keeps native controls alive through their OnDestroy
// callbacks. Release the deferred controls when the frame is finished.
class MauiControlLua {
public:
    explicit MauiControlLua(lua_State*,AppWindowServices* windows=nullptr);
    AppWindowServices* WindowServices() const { return mWindowServices; }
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
    // An imported frame transfers ownership to its shared native owner.
    std::unique_ptr<CMauiControl> Release(CMauiControl&);
    static void QueueDestroyed(CMauiControl&);
    static void CollectFrame(CMauiControl&);
    void Collect();
private:
    lua_State* mState;
    AppWindowServices* mWindowServices; // borrowed for the lifetime of the UI state
    std::vector<std::unique_ptr<CMauiControl>> mObjects;
};
} // namespace Moho
