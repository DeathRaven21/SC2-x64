#pragma once
#include "CustomAICategory.h"
#include "CustomAIIndex.h"
#include "STIStringMap.h"
#include "UISceneTransitions.h"
#include "UIListBox.h"

struct lua_State;
struct GSMPlayerData;
class GameSessionManager;

namespace Moho::UICustomAI {
// Dynamic elements remain valid while attached. The scene owns the
// original packed elements, and each generated group owns its additions.
struct ControlSet {
    ui::Scene* scene=nullptr;
    std::vector<std::unique_ptr<ui::Element>> nodes;
    ui::Element* Make(ui::Kind,const std::string& name);
    void Attach(ui::Scene&,ui::Element* detached=nullptr);
    ~ControlSet();
};
struct CategoryControls {
    ControlSet layers;
    int x=0,y=0;
    ui::Element* label=nullptr;
};
struct OptionControls {
    ControlSet layers;
    EditDefaults editDefaults;
    int x=0,y=0;
    ui::Element *group=nullptr,*back=nullptr,*name=nullptr,*value=nullptr;
    ui::Element *track=nullptr,*bar=nullptr,*left=nullptr,*right=nullptr,*button=nullptr;
    bool barActive=false,highlighted=false;
};

bool ReadSlot(const GameSessionManager&,int slot,GSMPlayerData&);               // 0xc758d0

struct Lobby;
enum class Action { ShowDropdown,PickSelection,SetRange,SetNumber,SetString,OK,Cancel };
struct Host {
    lua_State* lua=nullptr;
    ui::SceneTransitions transitions;
    const ui::ListBox::Font* listFont=nullptr;
    std::function<void(ui::Element&)> clearHighlight;
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<float(const char* font,const char* text)> labelWidth;
    Lobby* lobby=nullptr;
    std::function<void(const char*,Action)> bind;
    std::function<void(const char*)> unbind,remove;
    std::function<void()> opened,closing;
};

// Records from the option definition script are separate from the user's
// current key/value settings. Elements are borrowed from the loaded scene.
struct Menu {
    explicit Menu(Host& owner) : host(owner) {}                                // 0xc326a0
    Menu(const Menu&)=delete;
    Menu& operator=(const Menu&)=delete;
    Host& host;
    Categories categories;
    ui::Scene* scene=nullptr;
    bool initialized=false,open=false;
    ECustomAIDiff difficulty=ECAID_Easy;
    OptionList options;
    OptionIndex index;
    int width=480,height=24,x=width,y=height+5;
    ui::Element *group=nullptr,*blocker=nullptr,*background=nullptr,*dropdown=nullptr;
    ui::Element* selection=nullptr;
    ui::Element *scrollbar=nullptr,*up=nullptr,*down=nullptr,*downEnd=nullptr;
    int slot=0;
    STIStringMap settings;
    ui::ListBox list;
    std::vector<std::unique_ptr<AIOptionBase>> records;
    std::vector<std::unique_ptr<CategoryControls>> headings;
    std::vector<std::unique_ptr<OptionControls>> rows;

    CategoryControls* AddHeading(const std::string&,ui::Element* parent,int x,int y); // 0xc38360
    OptionControls* AddEdit(const std::string& key,int x,int y);                 // 0xc3ac40
    OptionControls* AddSelection(const std::string& key,int x,int y);            // 0xc39cc0
    OptionControls* AddRange(const std::string& key,int x,int y);                // 0xc386d0
    void RemoveHeading(CategoryControls*);
    void RemoveControls(OptionList);                                            // 0xc33410

    void ShowDropdown(ui::Element* trigger,bool close);                         // 0xc37e20
    void PickSelection(ui::ListBox&);                                           // 0xc38120

    void LoadDefinitions(ECustomAIDiff);                                       // 0xc347e0
    void ClearDefinitions();
    void LoadSettings(STIStringMap);                                            // 0xc338f0
    void Save();                                                               // 0xc33c30
    void LoadPlayer(const GSMPlayerData&);                                       // 0xc334d0
    void ApplyPreset(ECustomAIDiff);                                           // 0xc342e0
    void RefreshPreset();
    void SetRange(ui::Element* trigger,bool requireActive);                     // 0xc37bf0
    void ResetPosition();
    void Show(bool,int slot);                                                  // 0xc33010
    void Shutdown();                                                           // 0xc342c0
    bool Dispatch(Action,const MauiEvent&,ui::Element*,ui::ListBox* source=nullptr);
    void Initialize();                                                         // 0xc32e90
};
} // namespace Moho::UICustomAI