#include "UIStatusBar.h"
#include "MauiEvent.h"
#include "UISceneTextures.h"
#include <algorithm>

namespace Moho::ui {
namespace {
constexpr float pi=3.14159265f,turn=2.f*pi;

void Sector(PrimitiveBatch& batch,gpg::Rect2i rect,float sweep,float degrees,std::uint32_t color) {
    float count=sweep/(degrees*.017453292f);
    int segments=count>=1.f && count<2147483648.f?int(count):1;
    float step=sweep/float(segments);
    int width=rect.x1-rect.x0,height=rect.y1-rect.y0;
    float cx=float(rect.x0+width/2),cy=float(rect.y0+height/2);
    float radius=float(width)*.5f;
    TextureVertex center{{cx,cy,0},color,{0,0}};
    auto edge=[&](float angle) {
        float c=float(draw::Cosine(angle)),s=float(draw::Sine(angle));
        return TextureVertex{{cx+s*radius,cy-c*radius,0},color,{0,0}};
    };
    float angle=0;
    auto a=edge(angle);
    for (int i=0;i<segments;++i) {
        angle+=step;
        auto b=edge(angle);
        batch.DrawTriangle(center,a,b);
        a=b;
    }
}

void ClockHalf(PrimitiveBatch& batch,gpg::Rect2f r,const UIStatusBar::Half& half,
               float rotation,std::uint32_t color) {
    if (!half.angle) return;
    draw::Point2 center{(r.x1-r.x0)*.5f+r.x0,(r.y1-r.y0)*.5f+r.y0};
    draw::DrawRotatedQuad(batch,r,half.uv,r,color,center,rotation,half.pivot,half.angle);
}
} // namespace

void UIStatusBar::Refresh(Element& e,ID3DDeviceResources* device,SceneTextures* textures) {
    LoadSceneSheet(e.style.image.sheet,e.style.textures[0],e,device,textures);
}

bool UIStatusBar::Handle(Element& e,const MauiEvent& event,Element*& capture,const ActionSink& sink) {
    auto& s=e.style;
    if (s.barInteractive) {
        const bool press=event.type==MET_ButtonPress && event.keyCode==1;
        const bool drag=event.type==MET_MouseMotion && e.buttonPressed;
        if (press) e.buttonPressed=true;
        if (drag) capture=&e;
        if (event.type==MET_ButtonRelease) {
            e.buttonPressed=false;
            if (capture==&e) capture=nullptr;
        }
        if ((press || drag) && unsigned(s.barDirection)<4) {
            const auto& r=e.rect;
            const bool vertical=s.barDirection>=2;
            const float cursor=vertical?event.y:event.x;
            const int first=vertical?r.y0:r.x0,last=vertical?r.y1:r.x1;
            const float relative=s.barDirection&1?cursor-float(first):float(last)-cursor;
            UIStatusBar bar;
            bar.direction=s.barDirection;
            bar.SetValue(relative/float(int(unsigned(last)-unsigned(first))));
            s.fill=bar.fill;
        }
    }
    // Registered actions see the new value and the current capture state.
    return e.Dispatch(event,sink);
}

void UIStatusBar::SetValue(float value) {
    if (!(value<1.f)) value=1.f;
    if (value<0.f) value=0.f;
    fill=value;
    if (direction!=5) return;
    right.uv=left.uv={.5f,0,1,1};
    right.pivot=left.pivot={.5f,.5f};
    right.angle=std::min(value,.5f)*turn;
    left.angle=std::clamp(value-.5f,0.f,.5f)*turn;
}

void UIStatusBar::Draw(PrimitiveBatch& batch,gpg::Rect2i rect,bool textured) {
    const unsigned tint=SceneTint(color,opacity);
    if (!textured) {
        if (direction==4) Sector(batch,rect,fill*turn,step,tint);
        return;
    }
    gpg::Rect2f r{float(rect.x0),float(rect.y0),float(rect.x1),float(rect.y1)};
    float w=float(rect.x1-rect.x0),h=float(rect.y1-rect.y0);
    switch (direction) {
    case 0:
        r.x0=r.x1-w*fill;
        if (adjustUV) uv.x0=(r.x0-rect.x0)/w;
        break;
    case 1:
        r.x1=w*fill+r.x0;
        if (adjustUV) uv.x1=(rect.x1-r.x1)/w;
        break;
    case 2:
        r.y0=r.y1-h*fill;
        if (adjustUV) uv.y0=(r.y0-rect.y0)/h;
        break;
    case 3:
        r.y1=h*fill+r.y0;
        if (adjustUV) uv.y1=(rect.y1-r.y1)/h;
        break;
    case 5: {
        // Odd widths leave the central column in both halves.
        float half=float((rect.x1-rect.x0)/2);
        ClockHalf(batch,{r.x0,r.y0,r.x1-half,r.y1},left,pi,tint);
        ClockHalf(batch,{r.x0+half,r.y0,r.x1,r.y1},right,0,tint);
        return;
    }
    }
    draw::DrawClippedQuad(batch,r,uv,r,tint);
}
} // namespace Moho::ui
