#pragma once
#include "LuaBinder.h"
#include "LuaObject.h"
#include <array>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Moho::ui {
struct ObjectiveTarget {                                                       // 0xbec640
    std::string name,type;
    int tag=0;
    bool active=false;
    LuaObject value;
};
struct Objective {                                                             // 0xbec6d0
    std::string tag,type,title,description,progress,actionImage;
    std::map<int,ObjectiveTarget> targets;
    int startTime=0,timer=0,index=-1;
    std::string complete,extra;

    ObjectiveTarget& Target(int key);                                           // 0xbf3fa0
};
struct ObjectiveChange {                                                       // 0xbec820
    std::string tag,title;
    LuaObject data;
    std::string field;
};

// The display and notification queue observe the same objective, including
// any updates made before its notification is shown. Clear the objectives
// before releasing the Lua state that owns their target values.
class ObjectiveHud {
    std::unique_ptr<CScrLuaBinder> set,update;
    void Queue(Objective&);
    void Change(ObjectiveChange);
public:
    bool controller=false;
    std::vector<std::unique_ptr<Objective>> items;
    std::list<Objective*> notifications;
    std::array<bool,4> dirty{};
    bool added=false;
    std::function<void()> refresh;                                              // 0xbef080
    std::function<void(Objective&)> completed;

    void SetObjectives(const LuaObject&);                                       // 0xbedb20
    void SetObjectivesUpdate(const LuaObject&);                                 // 0xbef8f0
    void Clear();
    void Register(lua_State*);
    void Register(LuaInitGroups&);
};
} // namespace Moho::ui