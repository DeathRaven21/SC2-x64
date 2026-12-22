#pragma once
#include "UISceneEdit.h"
#include "TextureVertex.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho::ui {
inline unsigned EditColor(unsigned color,float opacity) { return SceneTint(color,opacity); }

template<class Measure,class Text,class Quad>
void DrawEdit(const Element& e,float ascent,float descent,Measure measure,Text emit,Quad quad) {
    // 0xb14fc0. Visible and selected ranges are character indices.
    auto& s=e.style;
    auto* edit=s.widget.GetEdit();
    if (!edit) return;
    auto& c=edit->caret;
    float x=float(e.rect.x0),y=float(e.rect.y0),baseline=y+ascent;
    auto solid=[&](unsigned texture,unsigned color,float l,float r,float b) {
        quad(texture,TextureVertex{{l,y,0},color,{0,0}},TextureVertex{{r,y,0},color,{1,0}},
                     TextureVertex{{r,b,0},color,{1,1}},TextureVertex{{l,b,0},color,{0,1}});
    };
    auto run=[&](int start,int end,bool selected) {
        if (start>=end) return;
        auto text=gpg::STR_Utf8SubString(s.text.c_str(),start,end-start);
        float width=measure(text.c_str());
        if (selected) {
            // The selection uses a solid texture. The vertex word is the
            // truncated opacity itself, independent of the text tint.
            unsigned color=s.opacity>=-0x1p63f && s.opacity<0x1p63f?
                unsigned(std::int64_t(s.opacity)):0;
            solid(edit->highlight,color,x,x+width,float(e.rect.y1));
        }
        unsigned tint=selected?edit->selectedColor:s.color;
        if (s.shadow) emit(text.c_str(),x+1,baseline+1,EditColor(0,s.opacity));
        emit(text.c_str(),x,baseline,EditColor(tint,s.opacity));
        x+=width;
    };
    int last=c.first+c.visible;
    run(c.first,std::min(c.start,last),false);
    run(std::max(c.first,c.start),std::min(c.end,last),true);
    run(std::max(c.first,c.end),last,false);
    if (c.focused && c.cursor>=c.first && c.cursor<=last) {
        auto prefix=gpg::STR_Utf8SubString(s.text.c_str(),c.first,c.cursor-c.first);
        float left=float(e.rect.x0)+measure(prefix.c_str());
        solid(s.color,EditColor(edit->caretColor,c.alpha),left,left+1,(descent+ascent)+y);
    }
}
} // namespace Moho::ui