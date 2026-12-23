#pragma once
#include "UISceneBindings.h"
#include "UISceneTransitions.h"

namespace Moho {
class Console;
class UserOrderContext;
namespace ui {
class SceneStack;
class SceneRuntime;

struct HudGroupsHost {
    explicit HudGroupsHost(SceneActions&,SceneStack* stack=nullptr);
    explicit HudGroupsHost(SceneRuntime&);
    SceneActions& actions;
    SceneTransitions transitions;
    bool controller=false,hidden=false;
    Element* worldFocus=nullptr;
    Console* console=nullptr;
    std::function<void()> clear;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<void(bool)> gestures,worldInput;
    std::function<void(Element*)> focus;
    std::function<std::string(const char*,const char*)> localize;
    std::function<void(Element&,const std::string&)> label;
    void BindPlayer(Console&,UserOrderContext&);
};

// Controller unit groups. The first unmodified release clears the
// existing world selection. Later releases toggle one category at a time.
class HudGroups {
public:
    enum Group : unsigned { Air,Land,Naval };
    explicit HudGroups(HudGroupsHost& context):host(context) {}                 // 0xbe3000
    ~HudGroups();
    HudGroups(const HudGroups&)=delete;
    HudGroups& operator=(const HudGroups&)=delete;

    void Initialize();                                                          // 0xbe3040
    void Shutdown();                                                            // 0xbe3110
    void Show(bool);                                                             // 0xbe3140
    void Label(const std::string&);                                             // 0xbe3290
    void Flash(const std::string&);                                             // 0xbe32c0
    void ClearFlashes();                                                        // 0xbe32f0
    void ClearSelection();                                                      // 0xbe3380
    bool Handle(const MauiEvent&);                                              // 0xbe33f0
    void Set(Group group,bool on) { toggled[group]=on; }                        // 0xbe2fa0, 0xbe2fc0, 0xbe2fe0
    bool Get(Group group) const { return toggled[group]; }                      // 0xbe2fb0, 0xbe2fd0, 0xbe2ff0
    bool Requested() const { return requested; }
    bool First() const { return first; }
    Scene* Panel() const { return panel; }
private:
    HudGroupsHost& host;
    Scene* panel=nullptr;
    bool requested=false,first=true;
    bool toggled[3]{};
    bool bound=false;
};
} // namespace ui
} // namespace Moho
