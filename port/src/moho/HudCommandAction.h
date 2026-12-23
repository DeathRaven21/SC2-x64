#pragma once
#include "HudCommandInput.h"
#include <functional>
#include <memory>
#include <string>

namespace Moho {
class UserOrderContext;
class RAbilityBlueprint;
struct WorldController;
struct DialogRequest;
namespace ui {
struct HudCommandScene;
struct SceneAnimations;

class HudCommandAction {
    HudCommandScene& layout;
    UserOrderContext& orders;
    // Dialog responses can outlive the command scene that opened them.
    struct Pending { HudCommandAction* owner; };
    std::shared_ptr<Pending> lifetime;
    LuaObject Definition(unsigned,const std::string&) const;
    RAbilityBlueprint* Lookup(const std::string&) const;
public:
    HudCommandAction(HudCommandScene& l,UserOrderContext& o)
        :layout(l),orders(o),lifetime(std::make_shared<Pending>(Pending{this})) {}
    HudCommandAction(const HudCommandAction&)=delete;
    HudCommandAction& operator=(const HudCommandAction&)=delete;
    std::function<std::string(const char*,const char*)> localize;
    std::function<void(const DialogRequest&)> dialog;
    std::function<void(const char*)> sound;
    std::function<void(Element&)> refresh;
    SceneAnimations* shortcutAnimations=nullptr;
    void Bind(WorldController&);
    bool Shortcut(unsigned slot,const char* name,unsigned caps);                // 0xbcdb50
    HudCommandInput Inputs();
    void Preview(unsigned command,const std::string& ability);                  // 0xbc64c0
    void Release(unsigned command,const std::string& ability);                 // 0xbc5da0
    void Confirm();                                                            // 0xbc6140
};
} // namespace ui
} // namespace Moho
