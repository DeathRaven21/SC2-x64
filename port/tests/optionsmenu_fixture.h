#pragma once
#include "mainmenu_fixture.h"

namespace optionsmenu {
using mainmenu::U;
using mainmenu::Check;
enum Page { Menu,Advanced,AudioVideo,Controls,Interface,Layout,SceneCount };
constexpr const char* aliases[]{
    "frontend_options","pc_frontend_adv_video_options","frontend_options_audiovideo",
    "frontend_options_controls","frontend_options_interface","frontend_options_conlayout"
};
enum Item {
    Wheel,Front,Game,Tooltip,List,DropDown,GControls,GInterface,GSound,GVideo,Tab,Radio,ScrollList,
    AltList,AltDropDown,AVGroup,AVFirst,ControlsGroup,ControlsFirst,InterfaceGroup,InterfaceFirst,
    Nav,Selection,Commands,Camera,SelectionBtn,CommandsBtn,CameraBtn,Scrollbar,FirstKey,Count=FirstKey+36
};
enum ActionId {
    SelectTab,Accept,Cancel,Reset,OptionButton,Decrement,Increment,Release,DropDownSelect,
    OpenAdvanced,CloseAdvanced,ShowBindings,HideBindings,Analog,Button,SelectButton,
    ChooseControls,ChooseInterface,ChooseAV,Storage,ShowTooltip,ShowLayout,LayoutAnalog,LayoutButton
};
inline std::string Name(int i) {
    constexpr const char* keys[]{
        "rs_menu_wheel","g_frontend","g_ingame","label_tooltip","dropdown_listbox","g_dropdown",
        "g_controls","g_interface","g_sound","g_video","btn_controls","rg_topbuttons","dropdown_scrollbox",
        "dropdown_listbox","g_dropdown","g_selection_group","selection01","g_selection_group","selection01",
        "g_selection_group","selection01","rg_nav","g_selection","g_commands","g_camera","btn_selection",
        "btn_commands","btn_camera","scrollbar"
    };
    if (i<FirstKey) return keys[i];
    auto n=i-FirstKey;
    constexpr const char* kind[]{"","_bind","_action"};
    return "key_"+std::to_string(n/3+1)+kind[n%3];
}
inline int Parent(int j) {
    return j<AltList?Menu:j<AVGroup?Advanced:j<ControlsGroup?AudioVideo:
           j<InterfaceGroup?Controls:j<Nav?Interface:Layout;
}
struct Trial {
    U i=0;
    bool Controller() const { return i&1; }
    bool InGame() const { return i&2; }
    bool PauseBlocked() const { return i&4; }
    bool BlocksCancel() const { return i&8; }
    bool GesturesHidden() const { return i&16; }
    bool BindingsBlocked() const { return i%7==0; }
    bool FrontendActive() const { return i%3!=2; }
    bool MainActive() const { return i%5==1; }
    bool Active(int j) const { return (i+j)%3!=2; }
    bool Visible(int j) const { return ((i*2654435769u)>>(j%32))&1; }
    bool Has(int j) const {
        return (j!=Wheel && j!=Tooltip && j!=Radio && j<FirstKey) || (i+j)%11!=6;
    }
    int LayoutIndex() const { return int((i/8)%5)-1; }
    int TabIndex() const { return int((i/4)%6)-1; }
    const char* TooltipKey() const { return i%3?"audio":"controller options with spaces"; }
};
inline Trial trial{};
inline int SceneId(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    for (int j=0;j<SceneCount;++j) if (!std::strcmp(alias,aliases[j])) return j;
    Check(false);
    return 0;
}
inline void Transition(int id,bool show) { std::printf(" scene%d=%d",id,int(show)); }
inline void Focus(int id) { std::printf(" focus%d",id); }
inline void Toggle(int id,bool notify) { std::printf(" check%d=%d",id,int(notify)); }
inline void RadioTab(int id) { std::printf(" tab%d",id); }
inline void Back(const char* sound) { std::printf(" back(%s)",sound); }
inline std::string Lookup(const char* group,const char* key) { return std::string(group)+"."+key; }
inline void LoadValues() { std::printf(" load"); }
inline void Display() { std::printf(" display"); }
inline void Bindings() { std::printf(" bindings"); }
inline void Save(bool a,bool b) { std::printf(" save%d%d",int(a),int(b)); }
inline void Pause(bool on) { mainmenu::Service("pause",on); }
inline void HideGestures() { std::printf(" hideGestures"); }
inline bool Blocked() { return trial.BlocksCancel(); }
inline void Flags(bool active,bool init,bool nav,bool changed,int index,int page,int selected,
                  int list,int dropdown,int wheel,bool pointer,const char* text) {
    std::printf(" %d%d%d%d/%d/%d/%d/%d/%d/%d/%d[%s] ",int(active),int(init),int(nav),int(changed),
                index,page,selected,list,dropdown,wheel,int(pointer),text);
}
struct Input {
    int key=1;
    U type=5,axis=0,button=14;
    int x=0,sampleX=0;
};
template<class Probe> void Dump(Probe& s) {
    s.Flags();
    for (int j=0;j<SceneCount;++j) std::printf("%d",int(s.Visible(j)));
    for (int j=0;j<FirstKey;++j) std::printf("%d",int(s.Flags(j)));
}
template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):1024;
    Probe s;
    for (int i=0;i<count;++i) {
        trial.i=U(i);
        s.Start();
        if (i%3==1) s.Activate(false);
        s.Initialize();
        s.Initialize();
        Dump(s);
        s.Activate(true);
        s.Activate(true);
        Dump(s);
        auto send=[&](int id,Input event={}) { std::printf(" %d",int(s.Dispatch(id,event))); };
        if (trial.Controller()) {
            send(ShowTooltip);
            send(Storage);
            send(SelectButton,{1,13,0,3});
            send(ChooseAV+i%3-2);
            Dump(s);
            send(ShowLayout);
            send(LayoutAnalog,{0,12,1,14,7849,32767});
            send(LayoutAnalog,{0,12,1,14,7850,-7849});
            send(LayoutAnalog,{0,12,2,14,7850,-7850});
            send(LayoutAnalog,{0,12,1,14,-32768,7850});
            send(LayoutAnalog,{0,12,1,14,12000,32000});
            Dump(s);
            send(LayoutAnalog,{0,12,1,14,-7850,-32768});
            send(LayoutButton,{1,16,0,5});
            send(LayoutButton,{1,16,0,U(i%3==0?2:3)});
            send(SelectButton,{1,16,0,3});
        } else {
            s.ScrollListOpen();
            for (int id:{SelectTab,OpenAdvanced,CloseAdvanced,ShowBindings,HideBindings,Accept,Cancel})
                send(id,{0});
            send(SelectTab);
            send(OpenAdvanced);
            Dump(s);
            send(CloseAdvanced);
            send(ShowBindings);
            Dump(s);
            send(HideBindings);
            send(i%3?Accept:Cancel);
        }
        s.Activate(false);
        Dump(s);
        s.Activate(true);
        s.Activate(false);
        s.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace optionsmenu
