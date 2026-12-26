#pragma once
#include "FrontendMenuHost.h"
#include "LuaObject.h"
#include "UIListBox.h"
#include <array>

struct lua_State;
namespace Moho {
class CUserPrefs;
struct DialogRequest;
enum class OptionsAction {
    Tab,Accept,Cancel,Reset,OptionButton,Decrement,Increment,Release,DropDown,
    Advanced,AdvancedAccept,ShowBindings,HideBindings,
    Analog,Button,SelectButton,Controls,Interface,AudioVideo,Storage,Tooltip,Layout,
    LayoutAnalog,LayoutButton
};

struct OptionsMenuHost : FrontendMenuHost<OptionsAction> {
    lua_State* lua=nullptr;
    CUserPrefs* preferences=nullptr;
    std::string profileName="Default";  // Empty keeps the selected local profile.
    unsigned profileAccountId=0;
    bool* navigationChanged=nullptr;
    bool inGame=false,pauseBlocked=false,gesturesHidden=false;
    bool bindingsBlocked=false,frontendActive=false,mainActive=false;
    bool fullscreen=false;
    bool blockPreferenceSave=false,adapterRestricted=false;
    unsigned viewCount=1;
    std::function<void(const char*,const char*)> restartPrompt;
    std::function<void(const DialogRequest&)> dialog;
    std::function<bool(ui::Element&,const MauiEvent&)> controlEvent;
    std::function<bool()> blocksCancel;
    std::function<void(bool)> pause,gameMenu;
    std::function<void()> hideGestures,clearPointer;
    std::function<void(ui::Element&,ui::Element&)> radio;
    std::function<void(ui::Element&,bool)> toggle;
    std::function<void(ui::Element&,int)> wheel;
    // The visual adapter sets the requested state and reports a change.
    std::function<bool(ui::Element&,int)> highlight;
    const ui::ListBox::Font* listFont=nullptr;
    int viewWidth=0,viewHeight=0;
    std::function<void(const char*)> selectionSound;
    std::function<void(ui::Element&)> configureScrollbar,closeDropDown;
    std::function<void(ui::Element&,float,float,float,float)> scrollRange;
    std::function<void()> loadValues,displayValues,displayBindings;
    std::function<void(bool,bool)> saveValues;
};

class OptionsMenu {
public:
    struct KeyRow { ui::Element *group=nullptr,*binding=nullptr,*action=nullptr; };
    enum class Type { Boolean,Number,String };
    struct Choice {
        std::string text,key;
        int number=0;
        bool flag=false;
    };
    struct Option {                                                           // 0xc5e1a0
        bool changed=false;
        std::string key;
        Type type=Type::Boolean;
        std::string group;
        int defaultIndex=0,defaultNumber=0,index=0,number=0;
        int minimum=0,maximum=0,increment=0;
        ui::Element *bar=nullptr,*label=nullptr;
        LuaObject set,ignore,update;
        std::string tooltip;
        std::vector<Choice> choices;
        bool pending=false,restart=false;
        bool HasValue() const;
        void PushValue(lua_State*) const;
    };
    explicit OptionsMenu(OptionsMenuHost& owner) : host(owner) {}               // 0xc5e2a0
    OptionsMenu(const OptionsMenu&)=delete;
    OptionsMenu& operator=(const OptionsMenu&)=delete;
    ~OptionsMenu()=default;                                                   // 0xc5e350
    void Initialize();                                                         // 0xc5e3c0
    void Shutdown();                                                           // 0xc5ebf0
    void Activate(bool);                                                       // 0xc5ed90
    void SetVisible(bool);                                                     // 0xc5edc0
    void LoadValues();                                                         // 0xc5ef90
    void DisplayValues();                                                      // 0xc615b0
    void SaveValues(bool forceAll,bool applyFlag);                             // 0xc61bf0
    void SavePreferences();                                                    // 0xc624f0
    void Close(bool save);                                                     // 0xc625a0,0xc625c0
    void OpenDropDown(ui::Element&);                                           // 0xc625d0
    ui::ListBox& ListFor(ui::Element&);
    void Choose(int option,int choice);                                        // 0xc62890
    void CycleRow(int row,bool previous);                                      // 0xc628d0
    void SelectNumber(const std::string& key,int number,bool silent);          // 0xc62b40
    void MarkChanged(const std::string& key);                                  // 0xc62c30
    void StepSlider(const char* control,bool increase);                        // 0xc62ce0
    void ReadSlider(const char* control);                                     // 0xc62e70
    void ResetGroup(const std::string& group);                                  // 0xc62ed0
    void SelectRow(ui::Element*);                                              // 0xc62f70
    void CancelPage();                                                         // 0xc65ec0
    void SelectTab(ui::Element&);                                              // 0xc62520
    void CloseDropDown();                                                      // 0xc62c90
    void SelectPage(ui::Scene*);                                               // 0xc63490
    void ShowLayout();                                                         // 0xc63560
    void HideLayout();                                                         // 0xc635d0
    void NextLayout();                                                         // 0xc63640
    void PreviousLayout();                                                     // 0xc63690
    void SetLayout(int);                                                       // 0xc636e0
    void ShowBindings();                                                       // 0xc63810
    void HideBindings();                                                       // 0xc63860
    bool BindingsVisible() const { return layout && layout->visible; }          // 0xc638b0
    void PopulateBindings();                                                   // 0xc638c0
    void ScrollLines(float);                                                   // 0xc64a50
    void ScrollPages(float);                                                   // 0xc64a90
    void ScrollTo(float);                                                      // 0xc64ae0
    bool Dispatch(OptionsAction,const MauiEvent&,ui::Element* source,const char* argument="");

    OptionsMenuHost& host;
    ui::Scene *menu=nullptr,*page=nullptr,*audioVideo=nullptr,*controls=nullptr,*interfacePage=nullptr;
    ui::Scene *advanced=nullptr,*layout=nullptr;
    std::vector<Option> values;
    ui::Element *dropdown=nullptr,*selected=nullptr,*list=nullptr;
    ui::Element* dropdownOwner=nullptr; // pointer field on the dropdown group
    std::array<ui::Element*,4> tabs{};
    bool active=false;
    int layoutIndex=0;
    std::vector<KeyRow> keys;
    ui::Element* scrollbar=nullptr;
    int keyOffset=0,keyCount=0;
    bool initialized=false;
private:
    std::map<ui::Element*,ui::ListBox> lists;
    void ReadOption(const std::string&,const LuaObject&);
    ui::Scene* OptionPage(const std::string& group,const std::string& name) const;
    void Highlight(ui::Element*,int);
    void HighlightArrows(int row,int state);
    Option* RowValue(int row);
    bool PreferencesBlocked() const;
    void Confirm(bool overwrite);
    void FinishPage(ui::Element*);
    bool Button(const MauiEvent&,const char*);
    void Analog(const MauiEvent&);
    void InitializeMouse();
    void InitializeController();
    void ShowAdvanced(bool);
    void SceneVisible(ui::Scene*,bool);
    void BackSound();
    void Scroll(int);
};
} // namespace Moho
