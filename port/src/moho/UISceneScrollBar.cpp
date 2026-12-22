#include "UISceneScrollBar.h"
#include "UISceneTextures.h"
#include "D3DResources.h"
#include "MauiEvent.h"

namespace Moho::ui {
void SceneScrollBar::Bind(ListBox& list) {
    query=[&list](int) {
        auto range=list.ScrollRange();
        return Range{range.minimum,range.maximum,range.first,range.last};
    };
    lines=[&list](int,float amount) { list.ScrollLines(amount); };
    pages=[&list](int,float amount) { list.ScrollPages(amount); };
    position=[&list](int,float row) { list.SetTop(row); };
}

void SceneScrollBar::Unbind() {
    lines={}; pages={}; position={}; query={};
}

void SceneScrollBar::Refresh(Element& e,ID3DDeviceResources* device,SceneTextures* textures) {
    LoadSceneSheet(track,background,e,device,textures);                                   // 0xb237c0
    Thumb(e,device,textures);
}

void SceneScrollBar::Thumb(Element& e,ID3DDeviceResources* device,SceneTextures* textures) {
    if (unsigned(state)>2) return;
    auto* tiles=paths.data()+(state==0?0:state==1?6:3);
    // 0xb23520 checks the three paths before issuing any requests and
    // releases only the first missing sheet, in start/middle/end order.
    if (tiles[0].empty()) { start.reset(); return; }
    if (tiles[2].empty()) { middle.reset(); return; }
    if (tiles[1].empty()) { end.reset(); return; }
    LoadSceneSheet(start,tiles[0],e,device,textures);
    LoadSceneSheet(middle,tiles[2],e,device,textures);
    LoadSceneSheet(end,tiles[1],e,device,textures);
}

void SceneScrollBar::SetState(Element& e,int next,ID3DDeviceResources* device,SceneTextures* textures) {
    if (state==next) return;
    state=next;
    Thumb(e,device,textures);
}

SceneScrollBar::Span SceneScrollBar::Measure(const gpg::Rect2i& rect,const Range& r) const {
    const float a=float(axis?rect.x1:rect.y0),b=float(axis?rect.x0:rect.y1);
    if (!(r[0]<r[1])) return {a,b};
    auto map=[&](float v) { return (v-r[0])/(r[1]-r[0])*(b-a)+a; };
    return {map(r[2]),map(r[3])};
}

bool SceneScrollBar::Handle(Element& e,const MauiEvent& event,Element*& capture,
                            ID3DDeviceResources* device,SceneTextures* textures) {
    const float cursor=axis?event.x:event.y;
    auto visual=[&](int next) { SetState(e,next,device,textures); };
    switch (event.type) {
    case MET_ButtonPress:
    case MET_ButtonDClick: {
        if (event.keyCode!=1) return false;
        const auto r=GetRange();
        const auto thumb=Measure(e.rect,r);
        auto& page=custom?customPages:pages;
        if (cursor<thumb.first) {
            if (page) page(axis,-1);
        } else if (cursor<thumb.last) {
            anchor=cursor;
            first=r[2];
            dragging=true;
            capture=&e;
            visual(2);
        } else if (cursor<float(axis?e.rect.x0:e.rect.y1)) {
            if (page) page(axis,1);
        }
        return true;
    }
    case MET_MouseEnter:
        if (cursor<Measure(e.rect,GetRange()).last) visual(dragging?2:1);
        break;
    case MET_MouseExit:
        visual(0);
        break;
    case MET_MouseMotion:
        if (dragging) {
            const auto r=GetRange();
            // Both orientations use the control height on this path.
            const float scale=(r[1]-r[0])/(float(e.rect.y1)-float(e.rect.y0));
            auto& move=custom?customPosition:position;
            if ((!custom || customPages) && move) move(axis,scale*(cursor-anchor)+first);
        }
        break;
    case MET_ButtonRelease:
        visual(0);
        dragging=false;
        if (capture==&e) capture=nullptr;
        return true;
    case MET_WheelRotation:
        // The custom path checks the page handler before dispatching lines.
        if (!axis && (!custom || customPages)) Move(event.wheelRotation>0?Up:Down);
        return true;
    default: break;
    }
    return false;
}
} // namespace Moho::ui