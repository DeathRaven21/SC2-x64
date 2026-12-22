#pragma once
#include "FrontendMenuHost.h"
#include "LuaObject.h"
#include <array>

struct lua_State;
namespace Moho {
class CUserPrefs;
enum class OptionsAction {
    Tab,Accept,Cancel,Reset,OptionButton,Decrement,Increment,Release,DropDown,
    Advanced,AdvancedAccept,ShowBindings,HideBindings,
    Analog,Button,SelectButton,Controls,Interface,AudioVideo,Storage,Tooltip,Layout,
    LayoutAnalog,LayoutButton
};

struct OptionsMenuHost : FrontendMenuHost<OptionsAction> {
    lua_State* lua=nullptr;
    CUserPrefs* preferences=nullptr;
    std::string profileName="Default";
    unsigned profileAccountId=0;
    bool* navigationChanged=nullptr;
    bool inGame=false,pauseBlocked=false,gesturesHidden=false;
    bool bindingsBlocked=false,frontendActive=false,mainActive=false;
    std::function<bool()> blocksCancel;
    std::function<void(bool)> pause,gameMenu;
    std::function<void()> hideGestures,clearPointer;
    std::function<void(ui::Element&,ui::Element&)> radio;
    std::function<void(ui::Element&,bool)> toggle;
    std::function<void(ui::Element&,int)> wheel;
    std::function<void(ui::Element&)> configureScrollbar,closeDropDown;
    std::function<void(ui::Element&,float,float,float,float)> scrollRange;
    std::function<void()> loadValues,displayValues,displayBindings;
    std::function<void(bool,bool)> saveValues;
};

class OptionsMenu {
public:
    struct KeyRow { ui::Element *group,*binding,*action; };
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
    std::array<ui::Element*,4> tabs{};
    bool active=false;
    int layoutIndex=0;
    std::vector<KeyRow> keys;
    ui::Element* scrollbar=nullptr;
    int keyOffset=0,keyCount=0;
    bool initialized=false;
private:
    void ReadOption(const std::string&,const LuaObject&);
    ui::Scene* OptionPage(const std::string& group,const std::string& name) const;
    void InitializeMouse();
    void InitializeController();
    void ShowAdvanced(bool);
    void SceneVisible(ui::Scene*,bool);
    void BackSound();
    void Scroll(int);
};
} // namespace Moho
