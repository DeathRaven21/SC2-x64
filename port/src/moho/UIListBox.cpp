#include "UIListBox.h"
#include "SimVectorCount.h"
#include "MauiEvent.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho::ui {
namespace {
int Integer(double n) {
    return n>=-2147483648. && n<2147483648.?int(n):std::numeric_limits<int>::min();
}
void Scroll(ListBox& list,unsigned visible,int delta,bool relative) {
    const int maximum=int(list.items.size()-visible);
    int target=int((relative?list.first:0u)+unsigned(delta));
    list.first=unsigned(std::max(0,std::min(maximum,target)));
}
} // namespace

unsigned ListBox::Append(const char* text) {
    unsigned index=unsigned(items.size());
    Insert(index,text);
    return index;
}
void ListBox::Insert(unsigned index,const char* text) {
    std::string value(text);
    if (items.size()==items.capacity()) items.reserve(SimVectorAppendCapacity<28>(items.size()));
    items.insert(items.begin()+index,std::move(value));
}
void ListBox::Replace(unsigned index,const char* text) {
    if (index<items.size()) items[index]=text;
}
void ListBox::Erase(unsigned index) {
    if (index<items.size()) items.erase(items.begin()+index);
    // The original leaves a selection equal to the new count intact.
    if (unsigned(selected)>items.size()) selected=-1;
}
void ListBox::Clear() {
    items.clear();
    selected=-1;
    first=0;
}
int ListBox::Row(float y) const {
    if (!element || !font) return -1;
    const auto& r=element->rect;
    const float line=font->height+Leading();
    if (!(line>0)) return -1;
    const float index=(y-float(r.y0))/line;
    const unsigned n=unsigned(Integer(index))+first;
    if (n>=items.size() || float(r.y1-r.y0)-std::floor(index)*line<line) return -1;
    return int(n);
}

bool ListBox::Handle(const MauiEvent& event,const ActionSink& sink) {
    bool handled=true;
    switch (event.type) {
    case MET_MouseMotion:
        if (trackHover) hover=Row(event.y);
        else handled=false;
        break;
    case MET_MouseExit:
        hover=-1;
        break;
    case MET_ButtonPress:case MET_ButtonDClick:
        selected=Row(event.y);
        break;
    case MET_WheelRotation:
        ScrollLines(event.wheelRotation>0?-1.f:1.f);
        break;
    case MET_Char:
        switch (event.keyCode) {
        case 0x13d:
            selected=std::max(0,int(unsigned(selected)-1));
            EnsureVisible(unsigned(selected));
            break;
        case 0x13f:
            selected=std::min(Count()-1,int(unsigned(selected)+1));
            EnsureVisible(unsigned(selected));
            break;
        case 0x138:case 0x170:case 0x139:case 0x171: {
            const bool up=event.keyCode==0x138 || event.keyCode==0x170;
            const unsigned previous=first,offset=unsigned(selected)-first;
            ScrollPages(up?-1.f:1.f);
            if (first==previous) selected=up?0:Count()-1;
            else {
                selected=int(first+offset);
                if (!up) selected=std::min(Count()-1,selected);
            }
            break;
        }
        case 0x13b:ToStart();selected=0;break;
        case 0x13a:ToEnd();selected=Count()-1;break;
        default:handled=false;break;
        }
        break;
    default:handled=false;break;
    }
    // Registered actions run even when the list handled the input itself.
    return (element && element->Dispatch(event,sink)) || handled;
}

unsigned ListBox::Visible() {
    if (!element || !font) return 0;
    const int height=int(unsigned(element->rect.y1)-unsigned(element->rect.y0));
    const float lines=(float(height)+Leading())/(font->height+Leading());
    const unsigned n=unsigned(Integer(std::floor(lines)));
    if (n>items.size()) {
        first=0;
        return unsigned(items.size());
    }
    if (first+n>items.size()) first=unsigned(items.size())-n;
    return n;
}
ListBox::Range ListBox::ScrollRange() {
    const unsigned previous=first;
    const unsigned visible=Visible();
    return {0.f,float(items.size()),float(previous),float(first+visible)};
}
void ListBox::ScrollLines(float count) {
    Scroll(*this,Visible(),Integer(std::nearbyint(count)),true);
}
void ListBox::ScrollPages(float count) {
    const unsigned n=Visible();
    const float lines=float(double(n)*count);
    Scroll(*this,n,Integer(std::nearbyint(lines)),true);
}
void ListBox::SetTop(float row) {
    Scroll(*this,Visible(),Integer(std::nearbyint(row)),false);
}
void ListBox::EnsureVisible(unsigned row) {
    const unsigned visible=Visible();
    if (row<first || row>=first+visible) SetTop(float(row));
}
void ListBox::Fit(bool measureWidth) {
    if (!element || !font) return;
    auto r=element->rect;
    if (measureWidth) {
        int width=0;
        if (font->width) for (const auto& value:items)
            width=std::max(width,Integer(font->width(value.c_str())));
        r.x1=int(unsigned(r.x0)+unsigned(width));
    }
    const int height=Integer(double(items.size())*font->height+Leading());
    r.y1=int(unsigned(r.y0)+unsigned(height));
    element->SetRect(r,true);
}
} // namespace Moho::ui