#pragma once
#include "LuaBinder.h"
#include <memory>
#include <string>
#include <vector>

namespace Moho {
class Entity;
class Sim;

void SetEntityAmbientSound(Entity&,const char* event,const std::string& tag);    // 0x7614a0

class EntityMarkerBindings {
public:
    explicit EntityMarkerBindings(LuaInitGroups&,Sim* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
