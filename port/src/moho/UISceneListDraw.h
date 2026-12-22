#pragma once
#include "UIListBox.h"
#include "UISceneLabelFont.h"
#include "TextureVertex.h"

namespace Moho::ui {
// Like a label, the list stores the requested key separately from the face.
// An unknown key or a failed acquisition retains the last usable font.
template<class Handle> struct SceneListFont : SceneLabelFont<Handle> {
    float Height() const { return this->font?this->font->Metrics().height:0; } // 0xb1ce60
    float Ascent() const { return this->font?this->font->Metrics().ascent:0; } // 0xb1ce80
    ListBox::Font Metrics() const {
        if (!this->font) return {};
        return {Height(),this->font->Metrics().externalLeading,
                [face=this->font](const char* s) { return face->Width(s); }};
    }
};

// 0xb1c6d0. Selection draws over the hover band, but the text of a hovered
// row still takes the hover color. A row clips text at the right edge only.
template<class Text,class Quad>
void DrawList(const Element& e,ListBox& list,float ascent,Text emit,Quad quad) {
    if (!list.font) return;
    const auto& s=e.style.list;
    const auto& r=e.rect;
    const float x=float(r.x0),y=float(r.y0),right=float(r.x1);
    const unsigned count=list.Visible();
    const double line=double(list.font->height)+list.Leading();
    auto panel=[&](unsigned texture,float top,float bottom) {
        quad(texture,TextureVertex{{x,top,0},~0u,{0,0}},
                     TextureVertex{{right,top,0},~0u,{1,0}},
                     TextureVertex{{right,bottom,0},~0u,{1,1}},
                     TextureVertex{{x,bottom,0},~0u,{0,1}});
    };
    panel(s.background,y,float(r.y1));
    auto band=[&](unsigned row,unsigned texture) {
        if (row<list.first || row>=list.first+count) return;
        float top=float(line*(row-list.first)+y);
        panel(texture,top,top+list.font->height);
    };
    if (s.hover) band(unsigned(list.hover),s.hoverBackground);
    if (s.selection) band(unsigned(list.selected),s.selectedBackground);
    const float width=float(int(unsigned(r.x1)-unsigned(r.x0)));
    for (unsigned n=0;n<count;++n) {
        unsigned row=list.first+n;
        if (row>=list.items.size()) return;
        unsigned color=e.style.color;
        if (s.hover && row==unsigned(list.hover)) color=s.hoverColor;
        else if (s.selection && row==unsigned(list.selected)) color=s.selectedColor;
        emit(list.items[row].c_str(),x,float(line*n+ascent+y),color,width);
    }
}
} // namespace Moho::ui