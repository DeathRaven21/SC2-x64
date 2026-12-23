#pragma once
#include "LuaBinder.h"
#include "UISceneBindings.h"
#include "UISceneTransitions.h"

namespace Moho::ui {
class SceneStack;

struct CustomSceneHost {
    explicit CustomSceneHost(SceneActions&,SceneStack* stack=nullptr);
    SceneActions& actions;
    SceneTransitions transitions;
    lua_State* game=nullptr;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
};

// Each active HUD owns a single custom scene alias. The stack, action
// table and game script state belong to the caller.
class CustomScene {
public:
    explicit CustomScene(CustomSceneHost& context):host(context) {}             // 0xbdf350
    ~CustomScene();                                                            // 0xbdf3b0
    CustomScene(const CustomScene&)=delete;
    CustomScene& operator=(const CustomScene&)=delete;
    void Load(std::string name);                                               // 0xbdf420
    void Shutdown();                                                           // 0xbdf5c0
    void SetVisible(bool);                                                     // 0xbdf5f0
    bool Close();                                                              // 0xbdf640
    Scene* Current() const { return scene; }
    const std::string& Name() const { return alias; }
private:
    CustomSceneHost& host;
    Scene* scene=nullptr;
    std::string alias;
    bool bound=false;
};

class CustomSceneBinding : public CScrLuaBinder {
public:
    CustomSceneBinding(LuaInitGroups&,CustomScene&);
};
} // namespace Moho::ui
