#include "UISceneRadio.h"
#include "UISceneCheckbox.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho::ui {
namespace {
// The two words preceding rotation move with each radio button. The
// original copies these 28 bytes directly and leaves child bounds alone.
struct Position {
    gpg::Rect2i rect;
    std::uint32_t a,b;
    float rotation;
    explicit Position(const Element& item)
        : rect(item.rect),a(item.mUnknown18),b(item.mUnknown1C),rotation(item.rotation) {}
    void Apply(Element& item) const {
        item.rect=rect;
        item.mUnknown18=a;
        item.mUnknown1C=b;
        item.rotation=rotation;
    }
};

int Pixel(float n) {
    return n>=-0x1p31f && n<0x1p31f?int(n):std::numeric_limits<int>::min();
}
} // namespace

int SceneRadio::Maximum(const Element& group) {
    int largest=0;
    for (auto* child:group.children)
        largest=std::max(largest,static_cast<Element*>(child)->selectionIndex);
    return largest;
}
Element* SceneRadio::Find(const Element& group,int index) {
    for (auto* child:group.children) {
        auto* e=static_cast<Element*>(child);
        if (e->selectionIndex==index) return e;
    }
    return nullptr;
}
Element* SceneRadio::Selected(const Element& group) {
    return Find(group,group.radioSelection);
}

void SceneRadio::Send(Element& e,const MauiEvent& event) const {
    if (dispatch) dispatch(e,event);
    else e.Dispatch(event,actions);
}

void SceneRadio::BindTextures(ID3DDeviceResources* device,SceneTextures* queue) {
    texture=[device,queue](Element& e,unsigned index) {
        // The radio and checkbox bind the same sheet and cached path slots.
        SceneCheckbox sheet;
        sheet.device=device;
        sheet.textures=queue;
        sheet.SetTexture(e,e.style.textures[index].c_str());
    };
}

void SceneRadio::Refresh(Element& e) const {
    if (texture && (!e.enabled || unsigned(e.buttonState)<=2))
        texture(e,e.ToggleTexture(unsigned(e.buttonState)));
}
void SceneRadio::SetState(Element& e,int state) const {
    if (e.buttonState==state) return;
    e.buttonState=state;
    Refresh(e);
}

void SceneRadio::EnableButton(Element& e,bool enabled) const {
    e.enabled=enabled;
    Refresh(e);
}

void SceneRadio::Enable(Element& group,bool enabled) const {
    for (auto* child:group.children) {
        auto& e=*static_cast<Element*>(child);
        if (e.kind==Kind::Toggle) EnableButton(e,enabled);
    }
}
void SceneRadio::Reset(Element& group) const {
    group.radioSelection=-1;
    for (auto* child:group.children) {
        auto& e=*static_cast<Element*>(child);
        if (e.kind==Kind::Toggle) Select(e,false);
    }
}

void SceneRadio::Rotate(Element& group,int steps) {
    if (!group.style.radioAnimate || !steps) return;
    auto n=std::size_t(Maximum(group))+1;
    if (n<2 || n>group.children.size()) return;
    auto offset=std::int64_t(steps)%std::int64_t(n);
    if (!offset) return;
    if (offset<0) offset+=n;
    std::vector<Element*> slots(n);
    for (auto* child:group.children) {
        auto* e=static_cast<Element*>(child);
        unsigned index=e->selectionIndex;
        if (index<n && !slots[index]) slots[index]=e;
    }
    if (std::find(slots.begin(),slots.end(),nullptr)!=slots.end()) return;
    std::vector<Position> positions;
    positions.reserve(n);
    for (auto* slot:slots) positions.emplace_back(*slot);
    for (std::size_t i=0;i<n;++i) positions[i].Apply(*slots[(i+offset)%n]);
}

void SceneRadio::Changed(Element& group,Element& selected) const {
    for (auto* child:group.children) {
        auto& e=*static_cast<Element*>(child);
        if (e.kind==Kind::Toggle && &e!=&selected) Select(e,false);
    }
    const int previous=group.radioSelection;
    group.radioSelection=selected.selectionIndex;
    if (previous!=-1) Rotate(group,int(unsigned(group.radioSelection)-unsigned(previous)));
}
void SceneRadio::Select(Element& e,bool checked,bool notify) const {
    e.checked=checked;
    auto* parent=static_cast<Element*>(e.parent);
    if (checked && parent && parent->kind==Kind::RadioGroup) Changed(*parent,e);
    if (e.checked && notify) {
        MauiEvent press;
        press.type=EMauiEventType(21);
        press.x=press.y=-1;
        Send(e,press);
    }
    Refresh(e);
}

void SceneRadio::Step(Element& group,bool next) const {
    const int nextIndex=int(unsigned(group.radioSelection)+(next?1u:~0u));
    auto* item=Find(group,nextIndex);
    if (!item) item=Find(group,next?0:Maximum(group));
    if (item) {
        group.radioSelection=item->selectionIndex;
        Select(*item,true);
    }
    Rotate(group,next?1:-1);
}

bool SceneRadio::GroupInput(Element& group,const MauiEvent& event) const {
    const int axis=group.style.radioAxis;
    if (axis && event.type==MET_JoystickButtonPress) {
        if (auto* target=Selected(group)) {
            auto press=event;
            press.type=EMauiEventType(22);
            Send(*target,press);
            return true;
        }
    } else if (event.type==MET_JoystickAnalogMotion && event.axis==EMJA_LeftThumbstick) {
        int amount=axis==1?-int(event.joystickY):axis==2?int(event.joystickX):0;
        if (std::abs(amount)>7849) Step(group,amount>0);
    }
    return group.Dispatch(event,actions);
}

bool SceneRadio::ButtonInput(Element& e,const MauiEvent& event) const {
    if (e.skipHit) return false;
    if (!e.enabled) return event.type!=MET_ButtonPress && e.Dispatch(event,actions);
    bool handled=true;
    if (event.type==MET_MouseEnter) SetState(e,e.buttonPressed?2:1);
    else if (event.type==MET_MouseExit) SetState(e,0);
    else if (event.type==MET_ButtonPress && event.keyCode==1) {
        SetState(e,2);
        e.buttonPressed=true;
    } else if (event.type==MET_ButtonRelease && event.keyCode==1) {
        const bool hit=e.Hit(Pixel(event.x),Pixel(event.y));
        if (hit && e.buttonPressed) {
            auto click=event;
            click.type=EMauiEventType(22);
            Send(e,click);
            Select(e,true);
        }
        SetState(e,hit?1:0);
        e.buttonPressed=false;
    } else handled=false;
    return e.Dispatch(event,actions) || handled;
}
bool SceneRadio::Handle(Element& e,const MauiEvent& event) const {
    if (e.kind==Kind::RadioGroup) return GroupInput(e,event);
    if (e.kind==Kind::Toggle) return ButtonInput(e,event);
    return e.Dispatch(event,actions);
}
} // namespace Moho::ui
