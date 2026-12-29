#pragma once
#include "UIScene.h"
#include <functional>

namespace Moho::ui {
// A scene owns the element. The list holds its live text, selection and
// scroll state. Font metrics and string widths come from the scene host.
struct ListBox {
    // A nine-slice frame extends beyond the list's text rectangle. Its
    // unhandled events still reach the list with the original mouse Y.
    // Keep buttons and scrollbars responsible for their own input.
    static Element* InputTarget(Element* hit) {
        if (hit && hit->kind==Kind::Frame9 && hit->events.empty() && hit->parent) {
            auto* owner=static_cast<Element*>(hit->parent);
            if (owner->kind==Kind::List) return owner;
        }
        return hit;
    }
    struct Font {
        float height=0,externalLeading=0;
        std::function<float(const char*)> width;
    };
    struct Range { float minimum,maximum,first,last; };
    Element* element=nullptr;
    const Font* font=nullptr;
    std::vector<std::string> items;
    int selected=-1,hover=-1;
    unsigned first=0;
    bool trackHover=false;

    float Leading() const { return font?font->externalLeading:0.f; }             // 0xb1cea0
    void Assign(const std::vector<std::string>& next) { items=next; }            // 0xb1cec0
    unsigned Append(const char*);                                               // 0xb1ced0
    void Insert(unsigned index,const char*);                                     // 0xb1cf80
    void Replace(unsigned index,const char*);                                    // 0xb1d020
    void Erase(unsigned index);                                                 // 0xb1d080
    void Clear();                                                               // 0xb1d100
    int Count() const { return int(items.size()); }                             // 0xb1c410
    int Selected() const { return selected; }                                    // 0xb1d1c0
    int Row(float y) const;
    bool Handle(const MauiEvent&,const ActionSink&);                             // 0xb1d1d0
    bool Scrollable(unsigned axis) const { return axis==0; }                     // 0xb1d450
    Range ScrollRange();                                                        // 0xb1d460
    void ScrollLines(float count);                                              // 0xb1d4f0
    void ScrollPages(float count);                                              // 0xb1d550
    void SetTop(float row);                                                     // 0xb1d5c0
    void ToStart() { SetTop(0.f); }                                             // 0xb1d610
    void ToEnd() { SetTop(float(items.size())); }                               // 0xb1d620
    bool CanScroll() { return Visible()<items.size(); }                          // 0xb1d670
    void EnsureVisible(unsigned row);                                           // 0xb1d6a0
    void Fit(bool measureWidth);                                                // 0xb1d6e0
    unsigned Visible();                                                         // 0xb1d7a0
};
} // namespace Moho::ui