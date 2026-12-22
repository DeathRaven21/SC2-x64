#include "UISceneCheckbox.h"
#include "UISceneTextures.h"
#include "D3DResources.h"
#include <climits>

namespace Moho::ui {
namespace {
// Packed names are unchecked/checked, with both disabled images last.
// The setter takes checked first, then unchecked, with down before over.
constexpr unsigned slots[]{3,5,4,6,0,2,1,7};
int Pixel(float n) { return n>=-0x1p31f && n<0x1p31f?int(n):INT_MIN; }
} // namespace

void SceneCheckbox::SetTextures(Element& e,const std::array<const char*,8>& names) {
    for (unsigned i=0;i<8;++i) e.style.textures[slots[i]]=names[i];
}

void SceneCheckbox::Initialize(Element& e) const {
    auto& paths=e.style.textures;
    // The radio definition chooses a path before converting its checked
    // word to a strict bool. Scene::Load saved that first path in slot 8.
    SetTexture(e,paths[e.kind==Kind::Toggle?8:e.checked?3:0].c_str());
    if (textures)
        for (unsigned slot:slots)
            if (slot<6) textures->Queue(paths[slot]);
}

void SceneCheckbox::SetTexture(Element& e,const char* name) const {
    auto& sheet=e.style.image.sheet;
    auto& path=e.style.textures[8];
    if (!name || !*name) {
        path.clear();
        sheet.reset();
        return;
    }
    if (textures && textures->collecting) textures->Queue(name,e);
    else {
        if (path==name && sheet) return;
        sheet=device?device->LoadTexture(name,nullptr,false):nullptr;
        if (sheet) sheet->GetTexture();
    }
    if (path.c_str()!=name) path=name;
}

void SceneCheckbox::Refresh(Element& e) const {
    auto& paths=e.style.textures;
    // The disabled case requests its texture first and still runs the
    // normal state switch, including its second texture request.
    if (!e.enabled) SetTexture(e,paths[e.checked?6:7].c_str());
    if (unsigned(e.buttonState)<=2)
        SetTexture(e,paths[(e.checked?3:0)+e.buttonState].c_str());
}

void SceneCheckbox::SetState(Element& e,int state) const {
    if (e.buttonState==state) return;
    e.buttonState=state;
    Refresh(e);
}

void SceneCheckbox::Send(Element& e,const MauiEvent& event) const {
    if (dispatch) dispatch(e,event);
    else e.Dispatch(event,actions);
}

void SceneCheckbox::Select(Element& e,bool checked) const {
    e.checked=checked;
    MauiEvent event;
    event.type=EMauiEventType(checked?21:23);
    event.x=event.y=-1;
    Send(e,event);
    Refresh(e);
}

bool SceneCheckbox::Handle(Element& e,const MauiEvent& event) const {
    if (event.type==MET_MouseEnter) SetState(e,e.buttonPressed?2:1);
    else if (event.type==MET_MouseExit) SetState(e,0);
    else if (event.type==MET_ButtonPress && event.keyCode==1) {
        SetState(e,2);
        e.buttonPressed=true;
    } else if (event.type==MET_ButtonRelease && event.keyCode==1) {
        e.buttonPressed=false;
        if (e.Hit(Pixel(event.x),Pixel(event.y))) {
            auto click=event;
            click.type=EMauiEventType(22);
            Send(e,click);
            SetState(e,1);
            Select(e,!e.checked);
        } else SetState(e,0);
    }
    return e.Dispatch(event,actions);
}
} // namespace Moho::ui