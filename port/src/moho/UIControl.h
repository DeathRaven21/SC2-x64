#pragma once
#include "gpg/Rect.h"
#include <string>
#include <vector>

namespace Moho::ui {

// The packed scene's edge constraints are offsets and flags in authoring
// coordinates. Keep them independent of the current, mutable screen rectangle.
struct Layout {
    struct Edge { int offset=0,enabled=0; };
    Edge left,right,top,bottom,middleX,middleY;
    int centerX=0,centerY=0;
};

struct Control {
    std::string name;
    gpg::Rect2i rect{};
    Layout layout;
    float rotation=0;
    bool visible=true;
    Control* parent=nullptr;
    std::vector<Control*> children; // all nodes belong to their scene

    void Arrange(int width,int height,const gpg::Rect2i* viewport=nullptr);      // 0xb11eb0
    void SetRect(gpg::Rect2i,bool moveChildren);                                // 0xb12080
    void SetRotation(float value) { rotation=value; }                         // 0xb12110
    static bool Contains(const gpg::Rect2i& r,int x,int y) {                  // 0xb11430
        return r.x0<=x && x<=r.x1 && r.y0<=y && y<=r.y1;
    }
    bool Hit(int x,int y) const;                                              // 0xb12120
    void SetVisible(bool);                                                    // 0xb121c0
    void SetParent(Control*);                                                 // 0xb121f0
    void AddChild(Control*);                                                  // 0xb12220
    void RemoveChild(Control*);                                               // 0xb12290
};

Control* FindControl(const std::vector<Control*>& controls,const char* name);   // 0xb20fc0
} // namespace Moho::ui
