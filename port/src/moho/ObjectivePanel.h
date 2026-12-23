#pragma once
#include "ObjectiveHud.h"
#include "UISceneTransitions.h"

namespace Moho { class CameraList; class CameraImpl; struct MauiEvent; }
namespace Moho::ui {
enum class ObjectiveAction {
    Select,MoveTo,ToggleText,DisplayDetail,HideDetail,Research,Close,
    Toggle,Analog,Button
};

struct ObjectiveTooltip {
    struct Placement {
        gpg::Rect2i bounds{};
        std::uint32_t word18=0,word1c=0;
        float rotation=0;
    };
    Scene* scene=nullptr;
    Element *group=nullptr,*label=nullptr;
    Placement large{},current{};
    bool active=false;
    void Load(Scene&);                                                         // 0xc19120
    void UseLarge();                                                           // 0xc19940
};

// The research scene repopulates its controls on a category change.
// Rebuild first, then resolve the technology in the current army.
struct ObjectiveResearch {
    std::function<bool()> hasArmy;
    std::function<void(const char*)> selectCategory;
    std::function<void(bool)> rebuild;
    std::function<unsigned(const std::string&)> id;                             // ResearchPanel::Id
    std::function<void(Element&)> focus;
    std::string group;
    std::vector<Element*> controls;

    Element* Find(unsigned id) const;                                          // 0xc00a60
    void Select(const std::string&);
};

struct SceneRadio;
struct ObjectiveController {
    SceneRadio* radio=nullptr;
    std::function<void(Element&,bool)> select;
    std::function<void(Element*)> focus;
    std::function<void(bool)> gestures;                                        // WorldViewGestures::Hide, Show
    std::function<void()> pause;
    Element* current=nullptr;
    Scene* secondary=nullptr;                                                   // 0x18f50a0
    bool navigation=false,secondaryActive=false,secondaryAllowed=true,locked=false;
};

struct ObjectivePanelHost {
    lua_State* lua=nullptr;
    SceneTransitions transitions;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,unbind;
    std::function<void(const char*,ObjectiveAction)> bind;
    std::function<std::string(const char*,const char*)> localize;
    ObjectiveTooltip* tooltip=nullptr;
    std::function<void(Element&,const std::string&)> setText;
    std::function<void(Element&,const char*)> setTexture;
    std::function<void(const char*)> prepareTexture;
    std::function<void(Element&)> refreshButton;
    CameraList* cameras=nullptr;
    std::function<void()> openResearch,closeResearch;
    ObjectiveResearch* research=nullptr;
    ObjectiveController* controller=nullptr;
    bool researchActive=false,tooltipBlocked=false;
    bool hidden=false,blocked=false;                                            // session +0x560, 0x18f3b25
    CameraImpl* worldCamera=nullptr;                                            // direct player view
};

// UI controls and the HUD data have independent lifetimes. The same
// objective can appear in a slot and in multiple pending notifications.
class ObjectivePanel {
    ObjectiveHud& hud;
    ObjectivePanelHost& host;
    Scene* status=nullptr;
    Element *message=nullptr,*popup=nullptr,*labels=nullptr,*arrow=nullptr,*close=nullptr;
    Element *research=nullptr,*text=nullptr,*title=nullptr,*progress=nullptr,*description=nullptr;
    std::array<Element*,4> buttons{},icons{},captions{},classes{};
    Element *summary=nullptr,*details=nullptr,*heading=nullptr,*savedFocus=nullptr;
    bool restoreSecondary=false;
    std::array<Element*,3> rows{},checks{},researchIcons{},names{};
    std::string primary,secondary;
    LuaObject layout;
    void Label(Element*,const std::string&);
    void Texture(Element*,const char*);
    void Completed(Objective&);
    void Notify(float delta);
    void Flash(float delta);
    void Enable(Element*,bool);
    void Focus(Element*);
    void Check(Element*,bool);
    void InitializeController();
    void ActivateController(bool);
    void RefreshController();
    void Cycle(bool forward);                                                  // 0xbf2f20
    void StepResearch(bool forward);                                           // 0xbf3860
    void HandleController(ObjectiveAction,const MauiEvent&,Element*);
    void Detail(bool show);                                                    // 0xbf1770
    void ResearchTarget(int index);                                            // 0xbf2fd0
    std::string ResearchIcon(const std::string&) const;                         // 0xbf2ba0
public:
    Scene* scene=nullptr;
    bool active=false,expanded=true;
    int count=0,selected=-1,researchCount=0,selectedResearch=1;
    std::array<Objective*,4> slots{};
    float remaining=0,gap=0,flash=0;

    ObjectivePanel(ObjectiveHud& h,ObjectivePanelHost& services) : hud(h),host(services) {}
    ~ObjectivePanel() { if (scene) Shutdown(); }
    ObjectivePanel(const ObjectivePanel&)=delete;
    ObjectivePanel& operator=(const ObjectivePanel&)=delete;
    bool Initialize();                                                         // 0xbecbd0
    void Activate(bool);                                                       // 0xbed5a0
    void Shutdown();                                                           // 0xbed810
    bool PopupVisible() const { return scene && popup && popup->visible; }       // 0xbf2ed0
    bool ResearchVisible() const { return scene && research && research->visible; } // 0xbf2f00
    bool DetailsVisible() const { return scene && details && details->visible; } // 0xbf2f10
    void ToggleText();                                                         // 0xbedab0
    void Tick(float delta);                                                    // 0xbeebf0
    void Refresh();                                                            // 0xbef080
    void MoveTo(Objective*);                                                   // 0xbf0920
    void MoveToSelected();                                                     // 0xbf1750, 0xbf2fb0
    bool RequestMoveTo(Element*,int button);                                   // 0xbf3460
    void ShowDetail(Element* source,bool clicked);                              // 0xbf13a0
    bool Dispatch(ObjectiveAction,const MauiEvent&,Element*);
    void HideLabels();                                                         // 0xbf1280
    void HidePopup();                                                          // 0xbf12b0
    void HideDetail();                                                         // 0xbf2ee0
};
} // namespace Moho::ui
