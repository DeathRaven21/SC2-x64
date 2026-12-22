#pragma once
#include "LuaBinder.h"
#include <functional>

namespace Moho {
class UIFrontEnd;
class FrontendLifecycle;

// The UI Lua state and its User registration group share the shell lifetime.
class FrontendBindings {
public:
    FrontendBindings(LuaInitGroups&,UIFrontEnd&,FrontendLifecycle&);
    std::function<bool()> useNewFrontend;
    void Activate(bool);
private:
    UIFrontEnd& front;
    FrontendLifecycle& lifecycle;
    CScrLuaBinder initialize,shutdown;
};
} // namespace Moho