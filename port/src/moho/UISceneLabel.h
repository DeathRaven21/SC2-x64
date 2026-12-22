#pragma once
#include "UILabelLines.h"
#include "UIScene.h"
#include <array>

namespace Moho::ui {
struct SceneLabel : LabelLines {
    using Emit=std::function<void(const char*,float,float,unsigned)>;
    float height=0,ascent=0;                                                   // font +0x14,0x18
    int first=0;                                                               // +0xf0
    bool Supports(int axis) const { return axis==0; }                         // 0xb1c0d0
    int PageSize(int pixels);                                                  // 0xb1c2d0
    std::array<float,4> Range(int pixels);                                     // 0xb1c0e0
    void ScrollLines(int pixels,float delta);                                  // 0xb1c150
    void ScrollPages(int pixels,float delta);                                  // 0xb1c1b0
    void ScrollTo(int pixels,float line);                                      // 0xb1c220
    void Top(int pixels) { ScrollTo(pixels,0); }                              // 0xb1c270
    void Bottom(int pixels) { ScrollTo(pixels,float(lines.size())); }          // 0xb1c280
    // A chat popup discards the oldest laid-out rows. The history label
    // scrolls instead. Both retain the full text for the next append.
    void ApplyView(LabelView view,int pixels) {
        if (view==LabelView::Bottom) Bottom(pixels);
        else if (view==LabelView::TrimOldest) {
            int count=PageSize(pixels);
            if (count>=0 && std::size_t(count)<lines.size())
                lines.erase(lines.begin(),lines.end()-count);
            PageSize(pixels);
        }
    }
    void Draw(const Element&,const Measure&,const Emit&) const;               // 0xb1af60
private:
    void DrawLine(const Element&,const std::string&,int,const Measure&,const Emit&) const; // 0xb1afd0
};
} // namespace Moho::ui
