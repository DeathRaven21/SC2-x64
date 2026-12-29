#include "GameHud.h"
#include "GameTime.h"
#include "HudFire.h"
#include "HudMap.h"
#include "HudIdleBuilders.h"
#include "HudSelection.h"
#include "GamePauseMenu.h"
#include "Localization.h"
#include "UISceneScripts.h"
#include "HudAbilityOrder.h"
#include "UserFrame.h"
#include "UserWorldView.h"
#include "UnitEnums.h"
#include <algorithm>
#include <string_view>

namespace Moho::ui {
namespace {
constexpr const char* slots[]={"acu","eng","land","air","sea","special"};
constexpr const char* fireModes[]={"firemode_returnfire","firemode_holdfire","firemode_holdground"};
constexpr auto& caps=HudCommandControls::buttons;
Element* Button(const Scene& scene,int x,int y) {
    if (!scene.visible) return nullptr;
    auto& layers=scene.Layers();
    for (auto i=layers.rbegin();i!=layers.rend();++i) {
        auto* e=*i;
        if (e->kind==Kind::Button && !e->skipHit && e->Hit(x,y)) return e;
    }
    return nullptr;
}
} // namespace

struct GameHud::Panels {
    HudIdleHost builders;
    HudIdleBuilders idle{builders};
    HudSelectionHost selection;
    HudSelection units;
    Element *slotHover=nullptr,*orderHover=nullptr;
    double counterTime=0,refreshAt=0;

    SceneActions actions;
    GamePauseHost pause{actions};
    GamePauseMenu menu{pause};
    DialogHost response;
    UIDialog dialog{response};
    std::map<std::string,std::string> words;

    Panels(SelectionBar& bar,ScenePainter& painter):units(selection,bar) {
        selection.painter=&painter;
        response.bind=[this](const char* name,DialogAction action) {
            actions.Bind(name,[this,action](Element&,const MauiEvent& event,const std::string&) {
                return dialog.Dispatch(action,event);
            });
        };
        response.unbind=[this](const char* name) { actions.Unbind(name); };
        pause.dialog=[this](const DialogRequest& request) { dialog.Show(request); };
        pause.localize=[this](const char*,const char* key) {
            auto it=words.find(key);
            return it==words.end()?std::string(key):it->second;
        };
    }
    void AttachMenu(lua_State* state,Scene& buttons,Scene& prompt) {
        // The painter already loaded fonts and both scenes. Copy just the
        // confirmation and fire-mode strings before releasing the script table.
        SceneScriptHost host;
        host.state=state;
        host.loadFonts=[] {};
        host.exists=[](const char* file) { return std::string_view(file)=="/lua/ui/ui_strings.lua"; };
        SceneScripts scripts;
        scripts.Initialize(host);
        for (auto* key:{"dialog_yes","dialog_no","dialog_ok","dialog_cancel"}) words[key]=LOC_Fallback(scripts.Text(key));
        for (auto* key:{"message","message_restart","endgame_sp","restart_sp"})
            words[key]=LOC_Fallback(scripts.Text(key,"exit_dialog"));
        for (auto* key:{"firemode_hold_fire","firemode_hold_ground","firemode_return_fire"})
            words[key]=LOC_Fallback(scripts.Text(key,"commands_menu"));
        response.load=[&prompt](const char* alias,const char*) {
            return std::string_view(alias)=="dialog"?&prompt:nullptr;
        };
        dialog.Initialize();
        pause.hasSession=true;
        menu.Attach(buttons);
    }
    void DetachMenu() {
        menu.Shutdown();
        if (dialog.Initialized()) dialog.Shutdown();
        response.load={};
    }
    ~Panels() { DetachMenu(); }
};

GameHud::GameHud(ID3DDeviceResources& device)
    :painter(device),panels(std::make_unique<Panels>(groups,painter)) {}

GameHud::~GameHud() {
    if (commandLayout.panel.scene) commandLayout.Shutdown();
}

bool GameHud::LoadCommands(lua_State* L) {
    if (commandLayout.panel.scene) commandLayout.Shutdown();
    orderIcons.ClearPending();
    commandHost.lua=L;
    commandHost.load=[this,L](const char*,const char* name) {
        return painter.Load(commands,L,name,width,height)?&commands:nullptr;
    };
    commandHost.bind=[this](const char* name,CommandAction action) { commandActions[name]=action; };
    commandHost.unbind=[this](const char* name) { commandActions.erase(name); };
    commandHost.prefetch=[this](const std::string& name) { orderIcons.Queue(name); };
    try {
        commandLayout.Initialize();
    } catch (const LuaRuntimeError& failure) {
        error=failure.what();
        return false;
    }
    commandLayout.panel.requested=false;
    return commandLayout.panel.scene && extras.Load(commandLayout);
}

void GameHud::Resize(int w,int h) {
    width=w;
    height=h;
    for (auto* scene:{&top,&menu,&dialog,&commands,&builders,&tray,&selected}) scene->Arrange(w,h);
}

bool GameHud::Load(lua_State* L,int w,int h) { return Load(L,w,h,false); }

bool GameHud::Load(lua_State* L,int w,int h,bool localFiles) {
    return Load(L,w,h,localFiles,nullptr);
}

bool GameHud::Load(lua_State* L,int w,int h,bool localFiles,const CUserPrefs* prefs) {
    panels->DetachMenu();
    panels->slotHover=panels->orderHover=nullptr;
    panels->units.Shutdown();
    panels->idle.Shutdown();
    width=w;
    height=h;
    if (!painter.Initialize(L) || !painter.Load(top,L,"hud",w,h) ||
        !painter.Load(menu,L,"ingame_menu",w,h) || !LoadCommands(L) ||
        !painter.Load(tray,L,"construction",w,h) || !painter.Load(selected,L,"hud_selection",w,h) ||
        !painter.Load(dialog,L,"ingame_dialog",w,h) || !painter.Load(builders,L,"hud_idle_builders",w,h)) return false;
    for (auto name:{"label_energy_val","label_mass_val","label_energy_rate","label_mass_rate",
                    "label_research_val","sb_research_bar","label_unitcap_val","label_clock",
                    "paused_bg","g_resources","g_menubar","g_map","map_image","bg_maximized",
                    "bg_minimized","minimap_minmax_arrow","b_research"}) {
        if (!top.Find(name)) { error=std::string("Missing HUD control ")+name;return false; }
    }
    auto required=[&](Scene& scene,const std::string& name) {
        if (scene.Find(name.c_str())) return true;
        error="Missing HUD control "+name;
        return false;
    };
    for (auto& c:caps) if (!required(commands,c.name)) return false;
    for (auto* name:fireModes) if (!required(commands,name)) return false;
    for (auto* name:{"orders_bg","g_firemode"}) if (!required(commands,name)) return false;
    for (auto* name:{"btn_acu","idle_acu","g_acu","g_idlebuilders"})
        if (!required(builders,name)) return false;
    for (unsigned i=0;i<idle.size();++i) {
        std::string slot=slots[i];
        if (!required(builders,"btn_"+slot) || !required(builders,"icon_"+slot) ||
            (i && !required(builders,"idlecount_"+slot))) return false;
    }
    for (auto* name:{"menu","b_minimap"}) if (!required(top,name)) return false;
    for (auto* name:{"b_resume","b_quit","blackbg"}) if (!required(menu,name)) return false;
    for (auto* name:{"b_1_2","b_2_2","t_dialog","temp_darken"})
        if (!required(dialog,name)) return false;
    if (!required(tray,"buildbar_bg") || !required(tray,"g_buildqueue")) return false;
    if (!required(selected,"selectbar_bg")) return false;
    tray.visible=selected.visible=false;
    menu.visible=false;
    dialog.visible=false;
    // The disabled background belongs to the button. The PC menu keeps
    // the original label color, including during replay playback.
    for (auto name:{"b_restart","b_save","b_load","b_options"}) {
        if (std::string_view(name)=="b_options"?bool(panels->pause.openOptions):localFiles) continue;
        if (auto* b=menu.Find(name)) b->enabled=false;
    }
    // Without a preference owner the original leaves the scene as loaded.
    mapOpen=prefs?HudMap{&top}.ApplyProfile(*prefs):top.Find("bg_maximized")->visible;
    top.Find("b_research")->enabled=false;
    for (auto* e:commands.Layers()) {
        e->visible=e->name=="orders_bg";
        for (auto& c:caps) if (e->name==c.name) e->visible=true;
    }
    auto& fire=*commands.Find("orders_firemode");
    auto original=fire.style.textures;
    for (int i=FIRESTATE_Mix;i<=FIRESTATE_HoldGround;++i) {
        HudFire::Icon{i}.Apply(fire);
        if (!painter.Prepare(fire)) return false;
    }
    fire.style.textures=std::move(original);
    fireSelection.clear();
    fireState=3;
    panels->idle.Attach(builders);
    panels->units.Attach(selected);
    panels->AttachMenu(L,menu,dialog);
    return true;
}

void GameHud::Resources(const UserOrderContext& orders,const UserFrameReceiver& receiver,
                        float fraction,float elapsed) {
    const auto current=receiver.FocusArmy();
    auto* a=current<orders.armies.size()?orders.armies[current]:nullptr;
    // 0xbe3fa0 uses a one-second performance-counter interval for the
    // economy even if simulation time stalls. The player can cap its frame
    // delta after a display reset. Offscreen hosts advance their own clock.
    if (liveCounters) panels->counterTime=GameSeconds();
    else panels->counterTime+=elapsed;
    const bool refresh=focus!=current || panels->counterTime>=panels->refreshAt;
    if (refresh) panels->refreshAt=panels->counterTime+1.;
    focus=current;
    status.Update(receiver.tick,fraction,a?&a->mEconomy:nullptr,
                  a?a->mValues17C[3]:0,a?a->mValues17C[2]:0,
                  painter.Color("units_maxed_out",0xffff0000),refresh);
    status.PaintClock(top);
    if (!a) return;
    if (refresh) status.PaintResources(top,top.Find("label_unitcap_val"));
    status.PaintResearch(top);
}

void GameHud::Orders(const UserOrderContext& orders) {
    unsigned available=~0u;
    bool any=false;
    HudFire::Icon icon;
    std::size_t count=0;
    bool changed=false;
    for (auto& item:orders.view.selected) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (!unit) continue;
        if (count>=fireSelection.size()) {
            fireSelection.push_back(unit->mId.value);
            changed=true;
        } else if (fireSelection[count]!=unit->mId.value) {
            fireSelection[count]=unit->mId.value;
            changed=true;
        }
        ++count;
        icon.Include(*unit);
        if (unit->mDead || ((unit->mId.value>>20)&255)!=focus) continue;
        auto& attrs=unit->mUnitVariable.mAttributes;
        any=true;
        available&=unsigned(attrs.mCommandCaps);
    }
    if (count!=fireSelection.size()) {
        changed=true;
        fireSelection.resize(count);
    }
    if (!any) available=0;
    HudCommandControls{commands}.SetCommon(available);
    if (changed) {
        commandLayout.panel.Selection(orders.view,SelectedUserUnits(orders.view));
        fireState=icon.state;
    } else if (icon.state!=fireState) {
        icon.Apply(*commands.Find("orders_firemode"));
        fireState=icon.state;
    }
    // A selection refresh closes the menu. A new draw of the same units
    // must leave it open long enough for the player to choose a state.
    if (changed || !(available&RULEUCC_RetaliateToggle)) fireOptions=false;
    commands.Find("g_firemode")->SetVisible(fireOptions);
}

bool GameHud::Builders(UserOrderContext& orders,UserFrameReceiver& receiver) {
    auto& controls=panels->idle;
    panels->builders.client=&orders;
    auto* army=receiver.Player().Army(focus);
    controls.Update(army,orders.rules);
    for (auto& list:idle) list.clear();
    if (!army) return true;
    if (auto* commander=controls.QuickSelect(); commander && builders.Find("btn_acu")->enabled)
        idle[0].push_back(commander->mId.value);
    for (unsigned i=0;i<HudIdleBuilders::Commander;++i)
        for (auto& entry:controls.Group(i)) if (auto* unit=entry.second.Get())
            idle[i+1].push_back(unit->mId.value);
    // BuildersFor reports the same order used by HudIdleBuilders::Invoke.
    auto& engineers=idle[HudIdleBuilders::Engineer+1];
    std::sort(engineers.begin(),engineers.end());
    for (auto* slot:slots) {
        auto* icon=builders.Find((std::string("icon_")+slot).c_str());
        if (!painter.Prepare(*icon)) return false;
    }
    return true;
}

void GameHud::GoToBuilder(const Element& source,WorldCamera& camera) {
    if (builders.visible) panels->idle.Invoke(source,&camera);
}

bool GameHud::Update(UserOrderContext& orders,UserFrameReceiver& receiver,
                     bool paused,float fraction,float elapsed,WorldOrderServices* services) {
    Resources(orders,receiver,fraction,elapsed);
    if (!extras.Update(commands,painter,orders,receiver.tick,fraction)) return false;
    Orders(orders);
    if (!Builders(orders,receiver)) return false;
    top.Find("paused_bg")->SetVisible(paused);
    if (!production.Update(tray,painter,orders,&receiver,services,elapsed,&top)) return false;
    panels->selection.client=&orders;
    panels->selection.sound=services?services->sound:nullptr;
    if (!panels->units.Refresh()) return false;
    return !selected.visible || !tray.visible;
}
bool GameHud::TopVisible() const {
    // HudTop::Bind and HudController::SetTopVisible hide the ordinary
    // resource, menu and minimap scene throughout a replay. Following
    // an army still updates the underlying state.
    return top.visible && !panels->pause.hidden && !panels->pause.replay;
}
void GameHud::ToggleMap() {
    mapOpen=!mapOpen;
    HudMap{&top}.SetMaximized(mapOpen);
}
GamePauseHost& GameHud::PauseHost() { return panels->pause; }
GamePauseMenu& GameHud::PauseMenu() { return panels->menu; }
UIDialog& GameHud::PauseDialog() { return panels->dialog; }
bool GameHud::HandleMenu(const Element& source,const Action& action,int keyCode) {
    if ((!menu.visible && !dialog.visible) || !source.enabled || !source.visible) return false;
    auto* item=(dialog.visible?dialog:menu).Find(source.name.c_str());
    if (!item || item!=&source) return false;
    MauiEvent event{};
    event.type=MET_ButtonRelease;
    event.keyCode=keyCode;
    return panels->actions.Dispatch(*item,event,action.name.c_str(),action.argument.c_str());
}
void GameHud::ShowMenu(bool value) {
    ConfirmExit(false);
    panels->menu.Show(value);
    fireOptions=false;
    commands.Find("g_firemode")->SetVisible(false);
}
void GameHud::ConfirmExit(bool value) {
    if (!value && panels->dialog.IsOpen()) panels->dialog.SetVisible(false);
    dialog.visible=menu.visible && value;
}
void GameHud::CycleFire(UserOrderContext& orders) {
    HudFire{commands}.Cycle(&orders);
    if (auto* options=commands.Find("g_firemode")) fireOptions=options->visible;
}
bool GameHud::HandleCommand(const Element& source,const Action& action,UserOrderContext& orders) {
    auto it=commandActions.find(action.name);
    if (it==commandActions.end()) return false;
    switch (it->second) {
    case CommandAction::Options: ToggleFireOptions();break;
    case CommandAction::FireMode: ChooseFire(action.argument,orders);break;
    case CommandAction::Extra: extras.Activate(orders,source);break;
    default: return CommandButton(orders,action.name,1);
    }
    return true;
}
void GameHud::ToggleFireOptions() {
    HudCommandControls{commands}.ToggleFire(1);
    fireOptions=commands.Find("g_firemode")->visible;
}
void GameHud::ChooseFire(const std::string& name,UserOrderContext& orders) {
    HudCommandControls{commands}.ChooseFire(1,name,[&](EFireState state) {
        HudFire{commands}.Set(orders,state);
    });
    fireOptions=commands.Find("g_firemode")->visible;
}
gpg::Rect2f GameHud::MapRect() const {
    auto r=top.Find("map_image")->rect;
    return {float(r.x0),float(r.y0),float(r.x1),float(r.y1)};
}
Element* GameHud::Find(const char* name) const {
    for (auto* scene:{&top,&commands,&builders,&tray,&selected,&menu,&dialog}) if (auto* e=scene->Find(name)) return e;
    return nullptr;
}
bool GameHud::SelectGroup(const SelectionBar::Action& action,bool rightClick) {
    return !menu.visible && panels->units.Activate(action,rightClick);
}

bool GameHud::KeepsWorldHover(const Element* focus) const {
    // 0xc27940 keeps the unit card for a free pointer or a control owned
    // by hud_commands. The command still owns mouse input.
    if (!focus) return true;
    const auto& layers=commands.Layers();
    return commands.visible && std::find(layers.begin(),layers.end(),focus)!=layers.end();
}
bool GameHud::WheelToWorld(const Element& focus) const {
    // MauiFrameInput::HandleMouse skips secondary targets on wheel events.
    // The minimap surface is picked separately, and scrollbars own their input.
    return focus.secondary && focus.kind!=Kind::Scroll && &focus!=top.Find("map_image");
}
bool GameHud::OnSelection(int x,int y) const {
    return selected.visible && !menu.visible && (groups.Hit(x,y).control ||
           selected.Find("selectbar_bg")->Hit(x,y));
}
void GameHud::AbilityPointer(const Element* hit,bool press,bool release) {
    // The PC scene receives the press before the simulation can lock the
    // slot. A disabled button ignores release and exit (0xb100f0). When it
    // becomes available again, 0xb10000 uses the state it last accepted.
    auto*& old=panels->orderHover;
    Element* next=nullptr;
    if (hit && commands.visible && hit->kind==Kind::Button && hit->name.compare(0,12,"orders_abil_")==0) {
        auto* item=commands.Find(hit->id);
        if (item==hit) next=item;
    }
    if (old!=next) {
        if (old && old->enabled) old->buttonState=0;
        if (next && next->enabled) next->buttonState=next->buttonPressed?2:1;
        old=next;
    }
    if (!next || !next->enabled) return;
    if (press) {
        next->buttonPressed=true;
        next->buttonState=2;
    } else if (release) {
        next->buttonPressed=false;
        next->buttonState=1;
    }
}
void GameHud::SelectionPointer(const Element* hit,bool press,bool release) {
    // A press can reduce the selection before the release arrives. Like
    // SceneButton, the now-disabled slot ignores both exit and release.
    // Its previous state returns when a group occupies that slot again.
    auto*& old=panels->slotHover;
    if (!selected.visible && !old) return;
    Element* next=nullptr;
    if (selected.visible && hit && hit->enabled)
        for (auto& slot:groups.Slots())
            if (hit==slot.control) { next=selected.Find(hit->id);break; }
    if (old!=next) {
        if (old && old->enabled) old->buttonState=0;
        old=next;
    }
    if (!next) return;
    if (press) next->buttonPressed=true;
    if (release) next->buttonPressed=false;
    next->buttonState=next->buttonPressed?2:1;
}
const Element* GameHud::SelectionDoubleClick(const Element* hit,int x,int y) const {
    if (!hit || dialog.visible || !OnSelection(x,y) || At(x,y)!=hit) return nullptr;
    // The portrait can own event 6 even when its parent slot no longer
    // accepts presses. SelUnitButton reads the receiving widget's own
    // zero-based selection index (0xbe7a70), independent of its name.
    auto* item=selected.Pick(x,y,true);
    if (!item || item->kind!=Kind::Image || unsigned(item->selectionIndex)>=groups.Slots().size() ||
        !groups.Slots()[item->selectionIndex].blueprint) return nullptr;
    auto event=item->events.find(MET_ButtonDClick);
    if (event!=item->events.end())
        for (const auto& action:event->second) if (action.name=="SelUnitButton") return item;
    return nullptr;
}
const Element& GameHud::RolloverTarget(const Element& button,int x,int y) const {
    // PC 0xb212a0 picks the foreground child. Its unhandled enter bubbles
    // to the button, but moving inside that child does not enter it again.
    if (auto* clock=extras.ClockAt(button,x,y)) return *clock;
    if (tray.visible) {
        const auto slot=production.Hover(x,y);
        if (slot.kind==ConstructionBar::Kind::SelectCargo && slot.control==&button) {
            auto* child=tray.Pick(x,y,true);
            for (auto* p=child?child->parent:nullptr;p;p=p->parent)
                if (p==&button) return *child;
        }
    }
    return button;
}

bool GameHud::OnProduction(int x,int y) const {
    return tray.visible && !menu.visible && (production.Hover(x,y).control ||
           tray.Find("buildbar_bg")->Hit(x,y));
}
const Element* GameHud::At(int x,int y) const {
    if (dialog.visible) {
        if (auto* button=Button(dialog,x,y)) return button;
        return dialog.Find("temp_darken");
    }
    if (menu.visible) {
        if (auto* button=Button(menu,x,y)) return button;
        return menu.Find("blackbg");
    }
    if (selected.visible) {
        if (auto* e=groups.Hit(x,y).control) return e;
        if (auto* e=selected.Find("selectbar_bg");e->Hit(x,y)) return e;
    }
    // g_buildqueue owns layout only. The queue plate skips input, so
    // right-clicking a vacated slot sets the factory rally point.
    if (tray.visible) {
        if (auto* e=production.Hover(x,y).control) return e;
        if (auto* e=tray.Find("buildbar_bg");e->Hit(x,y)) return e;
    }
    if (auto* e=Button(builders,x,y)) return e;
    if (auto* e=Button(commands,x,y)) return e;
    const bool showTop=TopVisible();
    if (showTop) {
        if (auto* e=Button(top,x,y)) return e;
        if (mapOpen && top.Find("map_image")->Hit(x,y)) return top.Find("map_image");
    }
    if (commands.visible && commands.Find("orders_bg")->Hit(x,y)) return commands.Find("orders_bg");
    if (builders.visible && builders.Find("g_idlebuilders")->Hit(x,y)) return builders.Find("g_idlebuilders");
    return showTop?top.Pick(x,y,true):nullptr;
}
const std::vector<unsigned>& GameHud::BuildersFor(const Element& button) const {
    static const std::vector<unsigned> empty;
    for (unsigned i=0;i<idle.size();++i)
        if (button.name==std::string("btn_")+slots[i]) return idle[i];
    return empty;
}
bool GameHud::Draw(PrimBatcher& batch,const Element* hover,const Element* pressed,
                   const std::function<bool(const Element&)>& surface,bool padCommands) {
    const ScenePainter::State state{width,height,hover,pressed,surface};
    return DrawMain(batch,state,padCommands) && DrawIdleBuilders(batch,state) && DrawModal(batch,state);
}

bool GameHud::DrawMain(PrimBatcher& batch,const ScenePainter::State& state,bool padCommands) {
    extras.Hover(commands,menu.visible?nullptr:state.hover,panels->pause.localize);
    for (auto* scene:{&top,&commands,&tray,&selected}) {
        // The command wheel fills the same region as the mouse order and
        // production panels. Keep their state current beneath it.
        if (scene==&top && !TopVisible()) continue;
        if (padCommands && (scene==&commands || scene==&tray || scene==&selected)) continue;
        if (scene->visible && !painter.Draw(batch,*scene,state)) return false;
    }
    return true;
}

bool GameHud::DrawIdleBuilders(PrimBatcher& batch,const ScenePainter::State& state) {
    return !builders.visible || painter.Draw(batch,builders,state);
}

bool GameHud::DrawModal(PrimBatcher& batch,const ScenePainter::State& state) {
    for (auto* scene:{&menu,&dialog})
        if (scene->visible && !painter.Draw(batch,*scene,state)) return false;
    return true;
}
} // namespace Moho::ui
