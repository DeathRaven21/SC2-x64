#pragma once
#include "UISceneBuiltins.h"
#include "UIListBox.h"

namespace Moho::ui {
class SceneTextures;

// The live scroll target belongs to the same packed scene. As with a list,
// a host can replace the line, page and position calls for a custom target.
struct SceneScrollBar : SceneScroll {
    using Sheet=std::shared_ptr<ID3DTextureSheet>;
    unsigned targetId=0;
    Element* target=nullptr;
    std::string background;
    std::array<std::string,9> paths;
    Sheet track,start,end,middle;                                             // 0xb227d0,0xb228b0
    int state=0;
    float anchor=0,first=0;
    bool dragging=false;
    std::function<void(int,float)> pages,position;
    std::function<void(int,float)> customPages,customPosition;

    void Bind(ListBox&);
    void Unbind();
    void Refresh(Element&,ID3DDeviceResources*,SceneTextures*);                // 0xb23950
    void SetState(Element&,int,ID3DDeviceResources*,SceneTextures*);           // 0xb23f90
    bool Handle(Element&,const MauiEvent&,Element*& capture,
                ID3DDeviceResources*,SceneTextures*);                         // 0xb23970
    struct Span { float first,last; };
    Span Measure(const gpg::Rect2i&,const Range&) const;
private:
    void Thumb(Element&,ID3DDeviceResources*,SceneTextures*);                  // 0xb238d0
};
} // namespace Moho::ui