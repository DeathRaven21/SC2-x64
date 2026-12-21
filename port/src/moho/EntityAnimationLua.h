#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Entity;
class RScaResource;
struct ResourceFactoryHost;

unsigned AddUserThreadAnimation(Entity&,const std::shared_ptr<RScaResource>&,float rate,bool looping);
unsigned AddUserThreadAnimation(Entity&,ResourceFactoryHost&,const char* animation,float rate,bool looping);
bool RemoveUserThreadAnimation(Entity&,unsigned id);
bool SetUserThreadAnimationRate(Entity&,unsigned id,float rate);
bool SetUserThreadAnimationLooping(Entity&,unsigned id,bool looping);

class EntityAnimationLuaBindings {
public:
    explicit EntityAnimationLuaBindings(LuaInitGroups&,ResourceFactoryHost* resources=nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
