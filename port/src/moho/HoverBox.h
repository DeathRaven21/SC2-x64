#pragma once
#include "ObjectivePanel.h"
#include "DoScript.h"

namespace Moho {
class UserFrameReceiver;
namespace ui {
class SceneRuntime;
class SceneTextures;
struct HoverInfo;

struct HoverBoxHost {
    lua_State* lua=nullptr;
    bool controller=false,hidden=false;
    const UserFrameReceiver* frames=nullptr;
    SceneTransitions transitions;
    SceneTextures* textures=nullptr;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<std::vector<std::string>(const char*,const char*,bool)> list;
    std::function<bool(lua_State*,const char*,const LuaReference*)> script;
    void Attach(SceneRuntime&);
};

// The same secondary scene is suspended by the research and objective
// screens. Its request flag and its actual visibility can differ.
class HoverBox {
    HoverBoxHost& host;
    bool loaded=false;
    void Bind(Scene&);
public:
    struct Row {                                                               // 0xc19e30
        Element *group=nullptr,*health=nullptr,*vet=nullptr,*shield=nullptr;
        Element *healthBar=nullptr,*shieldBar=nullptr,*vetBar=nullptr;
        Element *name=nullptr,*casual=nullptr,*devName=nullptr;
        Element *healthLabel=nullptr,*shieldLabel=nullptr,*rank=nullptr;
        Element *mass=nullptr,*energy=nullptr,*research=nullptr,*count=nullptr;
        Element* icon=nullptr;
        std::array<Element*,5> ranks{};
    };
    struct Controller {
        Element *healthBar=nullptr,*icon=nullptr,*name=nullptr;
        std::array<Element*,5> ranks{};
        Element *countLabel=nullptr,*count=nullptr,*resource=nullptr;
        Element *massLabel=nullptr,*mass=nullptr,*energyLabel=nullptr,*energy=nullptr;
        Element *researchLabel=nullptr,*research=nullptr;
    };
    ObjectiveController& controls;
    LuaObject& experience;
    std::array<Row,6> rows{};
    Controller pad;
    std::string iconRoot;

    HoverBox(HoverBoxHost&,ObjectiveController&,LuaObject&);                   // 0xc19e70
    ~HoverBox();                                                               // 0xc19f80
    HoverBox(const HoverBox&)=delete;
    HoverBox& operator=(const HoverBox&)=delete;
    bool Initialize();                                                         // 0xc1a040
    void Attach(Scene&);                                                       // borrow a scene from the player's HUD
    void Shutdown();                                                           // 0xc1ae00
    void Show(bool);                                                           // 0xc1bda0
    void Request(bool);                                                        // 0xc1bd5e
    Element* SetDesktop(const HoverInfo&);                                      // desktop controls in 0xc1ae20
};
} // namespace ui
} // namespace Moho
