#include "HudGamepad.h"
#include "HudCommandAction.h"
#include "HudControllerSlots.h"
#include "MauiFrameInput.h"
#include "Joystick.h"
#include "Console.h"
#include "UserWorldInput.h"
#include "UISceneDraw.h"
#include "UIScenePath.h"
#include "UISceneStack.h"
#include "DiskBdf.h"
#include "Disk.h"
#include "VirtualFileSystem.h"
#include "LuaUtility.h"
#include "Localization.h"
#include <utility>

namespace Moho::ui {
struct HudGamepad::State final : Listener<const UserSelectionChange&> {
    UserOrderContext& orders;
    UserWorldInput& world;
    ScenePainter& painter;
    BasicBDFLoadInterface files;
    SceneStackHost host{files};
    SceneStack stack{host};
    HudCommandHost commands;
    HudCommandScene layout{commands};
    HudControllerSlots slots{layout,0,{},{},{}};
    HudCommandAction actions{layout,orders};
    HudControllerSlots::Frame frame;
    std::map<std::string,CommandAction,std::less<>> bindings;
    Element* focus=nullptr;
    bool active=false,suspended=false;
    std::string error;

    State(UserOrderContext& o,UserWorldInput& input,ScenePainter& draw)
        : orders(o),world(input),painter(draw) {}
    ~State() {
        Unsubscribe();
        if (active) layout.Shutdown();
    }

    void OnEvent(const UserSelectionChange& change) override {
        layout.panel.Selection(orders.view,change.current);
    }

    void Prepare(Element& item) {
        if (!painter.Prepare(item) && error.empty()) error=painter.Error();
    }

    void UpdateSlots(const UserSelection& selected,bool keepIcons) {
        HudControllerSlots::Units live;
        live.reserve(selected.size());
        for (const auto& member:selected)
            if (auto* unit=dynamic_cast<UserUnit*>(member.second.Get())) live.push_back(unit);
        frame.rules=orders.rules;
        auto army=orders.view.army;
        frame.army=army<orders.armies.size()?orders.armies[army]:nullptr;
        slots.Update(live,frame,keepIcons);
    }

    bool Load(int width,int height) {
        if (active || !orders.view.lua) return false;
        host.width=width;
        host.height=height;
        host.resolve=[width,height](const char* name) {
            auto* fs=DISK_GetFileSystem();
            auto path=ScenePath(name,SceneWindowSuffix().c_str(),true,width,height,
                [fs](const char* key){ return !fs->Resolve(key).empty(); });
            return fs->Resolve(path.c_str());
        };
        commands.controller=true;
        commands.lua=orders.view.lua;
        commands.load=[this](const char* alias,const char* name) {
            auto* scene=stack.Load(alias,name);
            if (!scene) error=std::string("controller scene ")+name;
            else if (!painter.PrepareLayers(*scene,commands.lua)) error=painter.Error();
            return scene;
        };
        commands.remove=[this](const char* key){ stack.Remove(key); };
        commands.bind=[this](const char* name,CommandAction target){ bindings[name]=target; };
        commands.unbind=[this](const char* name){ bindings.erase(name); };
        auto& panel=layout.panel;
        panel.focus=[this](Element* item){ focus=item; };
        // The ability layer consumes analog events, including the return to
        // neutral. Stop any pending camera motion as it takes world focus.
        panel.world=[this](bool enabled){ if (!enabled) ClearMotion(); };
        panel.controllerSlots=[this](const UserSelection& selected,bool keepIcons){
            UpdateSlots(selected,keepIcons);
        };
        actions.sound=[this](const char* cue){
            if (auto& sound=world.Services().sound) sound(cue);
        };
        actions.refresh=slots.refresh=[this](Element& item){ Prepare(item); };
        slots.texture=[this](Element& item,const char* path){
            item.style.image.SetTexture(item,nullptr,path);
            Prepare(item);
        };
        active=true;
        try {
            layout.Initialize();
        } catch (const LuaRuntimeError& err) {
            error=err.what();
            return false;
        }
        if (!layout.commands || !panel.scene || !error.empty()) return false;
        if (!panel.scene->Find("l_abils")) {
            error="controller ability focus";
            return false;
        }
        actions.shortcutAnimations=stack.Animations(layout.commands);
        orders.selectionChanged.Subscribe(*this);
        return true;
    }

    bool Command(Element&,const MauiEvent& event,const char* name) {
        auto found=bindings.find(name);
        if (found==bindings.end()) return false;
        auto handler=actions.Inputs();
        switch (found->second) {
        case CommandAction::Button:return handler.Button(event);
        case CommandAction::Analog:return handler.Analog(event);
        default:return false;
        }
    }

    // The player also owns a keyboard/mouse path. Borrow these two hooks only
    // during delivery and restore the prior callbacks on every return or throw.
    struct Hooks {
        UserWorldInput& input;
        decltype(input.leftTrigger) trigger;
        decltype(input.pad.shortcut) shortcut;
        bool hasConsole;
        explicit Hooks(UserWorldInput& w):input(w),trigger(std::move(w.leftTrigger)),
            shortcut(std::move(w.pad.shortcut)),hasConsole(bool(w.pad.command)) {
            if (!hasConsole) w.pad.command=[](const char* text){ Console::Get().Execute(text); };
        }
        ~Hooks() {
            input.leftTrigger=std::move(trigger);
            input.pad.shortcut=std::move(shortcut);
            if (!hasConsole) input.pad.command={};
        }
    };

    bool Focused() const {
        auto* scene=layout.panel.scene;
        return !suspended && focus && scene && scene->visible;
    }

    static void ResolveCaption(Scene* scene) {
        if (!scene || !scene->visible) return;
        auto* item=scene->Find("label_abil_name");
        if (!item || !item->visible) return;
        auto& caption=item->style.text;
        if (caption.compare(0,5,"<LOC ")==0) caption=LOC_Fallback(std::move(caption));
    }

    bool Handle(const Joystick::State& live,const JoystickEvent& sample,WorldCursorState& cursor,
                CScriptObject* target) {
        if (!active || suspended || !error.empty()) return false;
        MauiEvent event;
        if (!MAUI_MakeJoystickEvent(event,sample)) return false;
        if (event.type==MET_JoystickDisconnected) {
            Reset();
            return false;
        }
        if (!world.Services().controller) return false;
        auto& panel=layout.panel;
        // Delivery copies the live buttons before mapping the queued event
        // (0x9a4130). The HUD checks that trigger byte against zero, while
        // the world input checks the event modifier's >50 threshold.
        panel.retainFocus=live.leftTrigger.value!=0;
        constexpr unsigned order[]{EMJB_DPadUp,EMJB_DPadLeft,EMJB_DPadRight,EMJB_DPadDown,
                                   EMJB_Y,EMJB_X,EMJB_B,EMJB_A};
        for (unsigned i=0;i<frame.held.size();++i) frame.held[i]=live.buttons[order[i]]!=0;
        if (Focused()) {
            return focus->Dispatch(event,[this](Element& item,const MauiEvent& e,const char* name,const char*) {
                return Command(item,e,name);
            });
        }

        Hooks prior(world);
        actions.Bind(world.pad);
        world.leftTrigger=[this](bool visible){ layout.panel.Show(orders.view,visible); };
        if (event.axis==EMJA_LeftTrigger) world.stick.leftTrigger=panel.requested;
        event.control.Set(target);
        return world.Handle(event,cursor);
    }

    void ClearMotion() {
        auto& stick=world.stick;
        stick.leftMoving=stick.large=false;
        stick.small=true;
        stick.leftX=stick.leftY=stick.turnX=stick.turnY=stick.rightY=stick.zoom=0;
        stick.focus.Set(nullptr);
    }

    void Reset() {
        auto& panel=layout.panel;
        if (panel.requested) panel.Show(orders.view,false);
        if (layout.commands) panel.transitions.SetVisible(*layout.commands,false);
        focus=nullptr;
        panel.retainFocus=false;
        frame.held.fill(false);
        if (world.Services().controller) {
            world.CancelSelection();
            world.CancelBuild();
            world.CancelEdit();
            if (world.areaSelection) world.CancelArea();
            world.Services().ResetFormation();
            world.accept={};
            world.cancel={};
            world.action={};
            world.select={};
        }
        ClearMotion();
        auto& stick=world.stick;
        stick.leftTrigger=stick.rightTrigger=stick.armed=false;
    }
};

HudGamepad::HudGamepad(UserOrderContext& orders,UserWorldInput& input,ScenePainter& painter)
    :state(std::make_unique<State>(orders,input,painter)) {}
HudGamepad::~HudGamepad()=default;
HudCommandAction& HudGamepad::Actions() { return state->actions; }
const HudCommandScene& HudGamepad::Layout() const { return state->layout; }
const std::string& HudGamepad::Error() const { return state->error; }
bool HudGamepad::Load(int w,int h) { return state->Load(w,h); }
bool HudGamepad::Handle(const Joystick& source,const JoystickEvent& sample,WorldCursorState& cursor,
                        CScriptObject* target) {
    return state->Handle(source.LastLiveState(),sample,cursor,target);
}
bool HudGamepad::Focused() const { return state->Focused(); }

void HudGamepad::Suspend(bool value) {
    if (!state->suspended && value) state->Reset();
    state->suspended=value;
}
bool HudGamepad::Tick(int tick,float fraction,float elapsed,bool retainMenu) {
    if (!state->active || !state->error.empty()) return false;
    if (state->suspended) return true;
    state->frame.tick=tick;
    state->frame.fraction=fraction;
    auto& panel=state->layout.panel;
    panel.retainMenu=retainMenu;
    panel.Tick(state->orders.view);
    State::ResolveCaption(panel.scene);
    State::ResolveCaption(state->layout.commands);
    state->stack.Update(elapsed);
    return state->error.empty();
}
bool HudGamepad::Draw(PrimBatcher& batch) {
    if (!state->active || !state->error.empty()) return false;
    if (state->suspended) return true;
    ScenePainter::State view{state->host.width,state->host.height,nullptr,nullptr,{}};
    for (auto& entry:state->stack.Entries()) {
        if (!entry.scene->visible) continue;
        if (!state->painter.Draw(batch,*entry.scene,view)) {
            state->error=state->painter.Error();
            return false;
        }
    }
    return true;
}
} // namespace Moho::ui
