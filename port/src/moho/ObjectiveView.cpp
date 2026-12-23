#include "ObjectiveView.h"
#include "MauiEvent.h"
#include "ResearchView.h"
#include <string_view>

namespace Moho::ui {
namespace {
// The local player can receive a LOC token before the language script
// has translated it. The text after the token is the fallback caption.
std::string Caption(std::string s) {
    for (std::size_t i=0;(i=s.find("<LOC ",i))!=std::string::npos;) {
        auto end=s.find('>',i);
        if (end==std::string::npos) break;
        s.erase(i,end+1-i);
    }
    return s;
}
} // namespace

ObjectiveView::ObjectiveView(lua_State* L,ObjectiveHud& hud,ScenePainter& shared)
    : painter(shared),panel(hud,host) {
    host.lua=L;
}

void ObjectiveView::Prepare(Element& e) {
    if (!painter.Prepare(e) && error.empty()) error=painter.Error();
}

bool ObjectiveView::Load(int w,int h,CameraImpl* camera,ResearchView* tree) {
    if (panel.scene) return false;
    width=w;
    height=h;
    research=tree;
    host.worldCamera=camera;
    SceneScriptHost config;
    config.state=host.lua;
    config.loadFonts=[] {}; // already loaded by the player's shared painter
    scripts.Initialize(config);
    host.localize=[this](const char* table,const char* key) { return Caption(scripts.Text(key,table)); };
    host.load=[this](const char* alias,const char* file)->Scene* {
        bool main=std::string_view(alias)=="objectives";
        auto& layer=main?screen:status;
        // The status scene uses its own literal path on both platforms.
        // ScenePainter resolves the .win BDF for the PC game archives.
        if (!painter.Load(layer,host.lua,main?file:alias,width,height)) {
            error=painter.Error();
            return nullptr;
        }
        return &layer;
    };
    host.bind=[this](const char* name,ObjectiveAction action) { aliases[name]=action; };
    host.setText=[](Element& e,const std::string& value) { e.style.text=Caption(value); };
    host.setTexture=[this](Element& e,const char* name) {
        e.style.image.SetTexture(e,nullptr,name);
        Prepare(e);
    };
    host.refreshButton=[this](Element& e) { Prepare(e); };
    if (research) {
        host.research=&jump;
        research->BindObjectives(jump);
        host.closeResearch=[this] { research->Close(); };
        host.openResearch=[this] {
            if (!research->Open() && !research->Toggle()) error=research->Error();
        };
    }
    if (!panel.Initialize() || !error.empty()) return false;
    for (auto* name:{"g_objective_popup","g_labels","btn_close","btn_zoomto",
                    "b_obj_icon_1","b_obj_icon_2","b_obj_icon_3","b_obj_icon_4",
                    "label_objective_name","label_objective_status","label_obj_text","label_objcomplete"})
        if (!Find(name)) {
            error=std::string("Missing objective control ")+name;
            return false;
        }
    return true;
}

const Element* ObjectiveView::Find(const char* name) const {
    if (auto* e=screen.Find(name)) return e;
    return status.Find(name);
}

bool ObjectiveView::Handles(const Element& control) const {
    // The PC slot icons dispatch SelectObjective on release even though
    // the scene does not serialize them as standard push buttons.
    for (const auto& [type,actions]:control.events)
        for (const auto& action:actions)
            if (aliases.count(action.name)) return true;
    return false;
}

const Element* ObjectiveView::At(int x,int y) const {
    if (!screen.visible || !panel.scene) return nullptr;
    auto& layers=screen.Layers();
    for (auto p=layers.rbegin();p!=layers.rend();++p) {
        auto* e=*p;
        if (!e->skipHit && e->Hit(x,y) && Handles(*e)) return e;
    }
    return nullptr;
}

Element* ObjectiveView::Button(const Element* value) const {
    if (!value) return nullptr;
    for (auto* e:screen.Layers()) if (value==e && Handles(*e)) return e;
    return nullptr;
}

bool ObjectiveView::Dispatch(Element& source,int type,int key) {
    MauiEvent event;
    event.type=EMauiEventType(type);
    event.keyCode=key;
    host.researchActive=research && research->Open();
    return source.Dispatch(event,[this](Element& e,const MauiEvent& input,const char* name,const char*) {
        auto action=aliases.find(name);
        return action!=aliases.end() && panel.Dispatch(action->second,input,&e);
    });
}

bool ObjectiveView::Click(const Element& source,bool right) {
    auto* e=Button(&source);
    if (!e || !screen.visible || !e->visible) return false;
    if (e->enabled) {
        int key=right?3:1;
        Dispatch(*e,MET_ButtonPress,key);
        if (!right) Dispatch(*e,22,key);
        Dispatch(*e,MET_ButtonRelease,key);
        jump.controls.clear();
    }
    return true;
}

void ObjectiveView::Advance(float delta,bool hidden,bool blocked) {
    host.hidden=hidden;
    host.blocked=blocked;
    panel.Tick(delta);
}

void ObjectiveView::Tick(const Element* hover,float delta,bool hidden,bool blocked) {
    Advance(delta,hidden,blocked);
    Hover(hover);
}

void ObjectiveView::Hover(const Element* hover) {
    auto* next=screen.visible?Button(hover):nullptr;
    if (next==hovered) return;
    if (hovered) Dispatch(*hovered,MET_MouseExit,0);
    hovered=next;
    if (hovered) Dispatch(*hovered,MET_MouseEnter,0);
}

bool ObjectiveView::Draw(PrimBatcher& batch,const Element* hover,const Element* pressed,float delta,
                         bool hidden,bool blocked) {
    Advance(delta,hidden,blocked);
    return Paint(batch,hover,pressed);
}

bool ObjectiveView::Paint(PrimBatcher& batch,const Element* hover,const Element* pressed) {
    Hover(hover);
    ScenePainter::State state{width,height,hover,pressed,{}};
    return error.empty() && (!screen.visible || painter.Draw(batch,screen,state)) &&
           (!status.visible || painter.Draw(batch,status,state));
}
} // namespace Moho::ui