#include "UIControl.h"
#include <algorithm>

namespace Moho::ui {
namespace {
void Align(int& lo,int& hi,int span,Layout::Edge first,Layout::Edge last,
           Layout::Edge middle,int center) {
    if (first.enabled) {
        int size=hi-lo;
        lo=first.offset;
        if (last.enabled!=1) hi=lo+size;
    }
    if (last.enabled) {
        int end=span-last.offset;
        if (first.enabled!=1) lo+=end-hi;
        hi=end;
    }
    if (middle.enabled) {
        int size=hi-lo;
        lo=span/2-middle.offset;
        if (last.enabled!=1) hi=lo+size;
    }
    if (center) {
        int size=hi-lo;
        // Both signed divisions truncate separately, including odd sizes.
        lo=span/2-size/2;
        hi=lo+size;
    }
}
} // namespace

void Control::Arrange(int width,int height,const gpg::Rect2i* viewport) {
    int x=0,y=0;
    if (viewport) {
        x=viewport->x0;
        y=viewport->y0;
        width=viewport->x1-x;
        height=viewport->y1-y;
    }
    int left=rect.x0-x,right=rect.x1-x,top=rect.y0-y,bottom=rect.y1-y;
    Align(left,right,width,layout.left,layout.right,layout.middleX,layout.centerX);
    Align(top,bottom,height,layout.top,layout.bottom,layout.middleY,layout.centerY);
    SetRect({left+x,top+y,right+x,bottom+y},true);
}

void Control::SetRect(gpg::Rect2i next,bool moveChildren) {
    auto old=rect;
    rect=next;
    if (!moveChildren) return;
    // Each edge follows the matching edge of the parent, including resizes.
    for (auto* child:children) {
        auto r=child->rect;
        child->SetRect({r.x0-old.x0+rect.x0,r.y0-old.y0+rect.y0,
                        r.x1-old.x1+rect.x1,r.y1-old.y1+rect.y1},true);
    }
}

bool Control::Hit(int x,int y) const {
    return visible && rect.x0<=x && x<=rect.x1 && rect.y0<=y && y<=rect.y1;
}

void Control::SetVisible(bool show) {
    visible=show;
    for (auto* child:children) child->SetVisible(show);
}

void Control::SetParent(Control* next) {
    if (parent) parent->RemoveChild(this);
    parent=next;
    if (parent) parent->AddChild(this);
}

void Control::AddChild(Control* child) {
    if (std::find(children.begin(),children.end(),child)==children.end()) children.push_back(child);
}

void Control::RemoveChild(Control* child) {
    auto it=std::find(children.begin(),children.end(),child);
    if (it!=children.end()) children.erase(it);
}

Control* FindControl(const std::vector<Control*>& controls,const char* name) {
    for (auto* entry:controls) if (entry->name==name) return entry;
    return nullptr;
}
} // namespace Moho::ui
