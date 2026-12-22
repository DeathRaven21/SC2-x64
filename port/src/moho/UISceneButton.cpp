#include "UISceneButton.h"
#include "UISceneTextures.h"
#include "D3DResources.h"
#include "../gpg/FloatMath.h"
#include <climits>

namespace Moho::ui {
namespace {
int Pixel(float n) { return n>=-0x1p31f && n<0x1p31f?int(n):INT_MIN; }
} // namespace

void SceneButton::Initialize(Element& e) const {
    auto& paths=e.style.textures;
    SetTexture(e,paths[0].c_str());
    e.style.opacity=gpg::LoadX87(e.style.opacity);
    if (textures)
        for (unsigned slot:{0u,2u,1u,3u}) textures->Queue(paths[slot]);
}

void SceneButton::SetTexture(Element& e,const char* name) const {
    auto& sheet=e.style.image.sheet;
    auto& path=e.style.textures[8];
    if (!name || !*name) {
        if (sheet) {
            path.clear();
            sheet.reset();
        }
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

void SceneButton::Refresh(Element& e) const {
    auto& paths=e.style.textures;
    if (!e.enabled) SetTexture(e,paths[3].c_str());
    else if (unsigned(e.buttonState)<=2) SetTexture(e,paths[e.buttonState].c_str());
}

void SceneButton::SetState(Element& e,int state) const {
    SetButtonState(e,state,[this](Element& item){ Refresh(item); });
}

void SceneButton::Send(Element& e,const MauiEvent& event) const {
    if (dispatch) dispatch(e,event);
    else e.Dispatch(event,actions);
}

bool SceneButton::Handle(Element& e,const MauiEvent& event) const {
    if (!e.enabled) return event.type!=MET_ButtonPress && e.Dispatch(event,actions);
    bool handled=true;
    if (event.type==MET_MouseEnter) SetState(e,e.buttonPressed?2:1);
    else if (event.type==MET_MouseExit) SetState(e,0);
    else if (event.type==MET_ButtonDClick) {
        auto press=event;
        press.type=MET_ButtonPress;
        Send(e,press);
        handled=false;
    } else if (event.type==MET_ButtonPress && event.keyCode==1) {
        SetState(e,2);
        e.buttonPressed=true;
    } else if (event.type==MET_ButtonRelease) {
        const bool hit=e.Hit(Pixel(event.x),Pixel(event.y));
        if (hit && e.buttonPressed) {
            auto click=event;
            click.type=EMauiEventType(22);
            Send(e,click);
        }
        SetState(e,hit?1:0);
        e.buttonPressed=false;
    } else if (event.type==21) SetState(e,1);
    else if (event.type==23) SetState(e,0);
    else handled=false;
    return e.Dispatch(event,actions) || handled;
}
} // namespace Moho::ui