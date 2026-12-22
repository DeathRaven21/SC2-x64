#include "UISceneSlider.h"
#include "D3DResources.h"
#include "MauiEvent.h"
#include <algorithm>
#include <climits>

namespace Moho::ui {
namespace {
int Pixel(float value) { return value>=-0x1p31f && value<0x1p31f?int(value):INT_MIN; }

// 0xb244d0, 0xb245d0. Sliders resolve their sheets immediately, even while
// the other controls are collecting names for the asynchronous preload.
void Load(std::shared_ptr<ID3DTextureSheet>& sheet,ID3DDeviceResources* device,const std::string& name) {
    sheet=device && !name.empty()?device->LoadTexture(name.c_str(),nullptr,false):nullptr;
    if (sheet) sheet->GetTexture();
}
} // namespace

void SceneSlider::Initialize(Element& item,ID3DDeviceResources* device) {
    Load(track,device,item.style.textures[0]);
    Load(thumb,device,item.style.textures[1]);
    Refresh(item,device);
}

void SceneSlider::Refresh(Element& item,ID3DDeviceResources* device) {
    if (unsigned(state)<=2)
        Load(thumb,device,item.style.textures[state==0?1:state==1?3:2]);
}

void SceneSlider::SetState(Element& item,int value,ID3DDeviceResources* device) {
    if (state==value) return;
    state=value;
    Refresh(item,device);
}

gpg::Rect2i SceneSlider::HandleRect(const Element& e) const {
    if (!thumb) return {};
    auto size=thumb->GetSize();
    if (axis!=1) return {};
    auto& r=e.rect;
    int x=int(unsigned(r.x0)+unsigned(index)*unsigned(step));
    int mid=int(unsigned(r.y0)+unsigned(int(unsigned(r.y1)-unsigned(r.y0))/2));
    int y=Pixel(float(mid)-size.y*.5f);
    return {x,y,Pixel(float(x)+size.x),Pixel(float(y)+size.y)};
}

int SceneSlider::Maximum(const Element& e) const {
    if (!thumb) return 0;
    float half=thumb->GetSize().x*.5f;
    if (axis!=1 || !step) return 0;
    int right=Pixel(float(e.rect.x1)-half);
    int left=Pixel(float(e.rect.x0)+half);
    int length=int(unsigned(right)-unsigned(left));
    return length==INT_MIN && step==-1?0:length/step;
}

bool SceneSlider::Handle(Element& e,const MauiEvent& event,Element*& capture,ID3DDeviceResources* device) {
    auto hit=[&] { return thumb && Control::Contains(HandleRect(e),Pixel(event.x),Pixel(event.y)); };
    if (event.type==MET_ButtonPress) {
        if (hit()) {
            pressed=true;
            SetState(e,2,device);
        }
    } else if (event.type==MET_MouseExit) SetState(e,0,device);
    else if (event.type==MET_MouseMotion) {
        if (pressed) {
            if (axis==1 && thumb && step)
                index=Pixel((event.x-(float(e.rect.x0)+thumb->GetSize().x*.5f))/float(step));
            else if (!axis && step)
                index=Pixel((event.y-float(e.rect.y0))/float(step));
            index=std::max(0,std::min(index,Maximum(e)));
            capture=&e;
        } else SetState(e,hit()?1:0,device);
    } else if (event.type==MET_ButtonRelease) {
        SetState(e,0,device);
        pressed=false;
        if (capture==&e) capture=nullptr;
    }
    return false;
}
} // namespace Moho::ui