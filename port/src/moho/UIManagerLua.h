#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class UIEventPump {
public:
    virtual ~UIEventPump()=default;
    virtual bool Pending()=0;
    virtual void Dispatch()=0;
};

class UIManagerBindings {
public:
    UIManagerBindings(LuaInitGroups&,UIEventPump&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
void RegisterUIManagerLua(lua_State*,UIEventPump&);
} // namespace Moho