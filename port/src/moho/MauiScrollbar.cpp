#include "MauiScrollbar.h"
#include "GlyphRenderer.h"
#include "GridLine.h"
#include "PrimitiveBatch.h"
#include "DrawPoints.h"

namespace Moho {
namespace {
struct ScrollbarInfo final : gpg::RType {
    ScrollbarInfo() {
        gpg::RTYPE_Register(&typeid(CMauiScrollbar),this,".?AVCMauiScrollbar@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CMauiScrollbar);
        auto* base=gpg::RTYPE_Of<CMauiControl>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiScrollbar"; }
};
} // namespace

void CMauiScrollbar::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static ScrollbarInfo info;
}
gpg::RType* CMauiScrollbar::GetClass() const { return gpg::RTYPE_Of<CMauiScrollbar>(); }
gpg::RRef CMauiScrollbar::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiScrollbar::CMauiScrollbar(const LuaObject& table,CMauiControl* parent,EMauiScrollAxis axis)
    : CMauiControl(table,parent,"scrollbar"),mAxis(axis) {
    RegisterReflection();
}
CMauiScrollbar::~CMauiScrollbar()=default;

void CMauiScrollbar::SetTextures(const Textures& parts) {
    for (std::size_t i=0;i<parts.size();++i) if (parts[i]) mTextures[i]=parts[i];
}

std::array<float,2> CMauiScrollbar::Project(float first,float last,const MauiScrollValues& range) {
    const float span=range[1]-range[0];
    return {((range[2]-range[0])/span)*(last-first)+first,
            ((range[3]-range[0])/span)*(last-first)+first};
}

void CMauiScrollbar::Draw(PrimitiveBatch& batch,unsigned) {
    const float l=mLeft.Get(),t=mTop.Get(),r=mRight.Get(),b=mBottom.Get();
    MauiScrollValues range{};
    if (auto* target=Scrollable()) range=target->GetScrollValues(mAxis);
    const bool vertical=mAxis==MSA_Vert;
    const float first=vertical?t:r,last=vertical?b:l;
    auto extent=range[1]>range[0]?Project(first,last,range):std::array<float,2>{first,last};
    float start=float(FloorToInt(extent[0])),end=float(FloorToInt(extent[1]));
    gpg::fastvector_n<draw::Point2,4> uv;
    draw::AppendPoint(uv,{0,vertical?0.f:1.f});
    draw::AppendPoint(uv,{vertical?1.f:0.f,0});
    draw::AppendPoint(uv,{1,vertical?1.f:0.f});
    draw::AppendPoint(uv,{vertical?0.f:1.f,1});
    auto* renderer=dynamic_cast<IGlyphRenderer*>(&batch);
    if (!renderer) return;
    auto quad=[&](float x0,float y0,float x1,float y1) {
        renderer->DrawQuad({{x0,y0,0},mColor,{uv[0].x,uv[0].y}},
                           {{x1,y0,0},mColor,{uv[1].x,uv[1].y}},
                           {{x1,y1,0},mColor,{uv[2].x,uv[2].y}},
                           {{x0,y1,0},mColor,{uv[3].x,uv[3].y}});
    };
    if (mTextures[0]) {
        renderer->SetTexture(mTextures[0]);
        quad(l,t,r,b);
    }
    if (!mTextures[2] || !mTextures[3] || !mTextures[1]) return;
    const float bottom=float(mTextures[3]->height),top=float(mTextures[2]->height);
    const float caps=top+bottom;
    if (end-start<=caps) {
        const float center=end-(end-start)*.5f;
        start=center-top;
        end=center+bottom;
    }
    renderer->SetTexture(mTextures[2]);
    if (vertical) quad(l,start,r,start+top);
    else quad(start-top,t,start,b);
    renderer->SetTexture(mTextures[3]);
    if (vertical) quad(l,end-bottom,r,end);
    else quad(end,t,end+bottom,b);
    if (std::fabs(end-start)>caps) {
        renderer->SetTexture(mTextures[1]);
        if (vertical) quad(l,start+top-1,r,end-bottom);
        else quad(end+bottom,t,start-top,b);
    }
}

bool CMauiScrollbar::HandleEvent(const MauiEvent& event) {
    if (event.type==MET_WheelRotation) {
        if (auto* target=Scrollable();target && mAxis==MSA_Vert)
            target->ScrollLines(mAxis,event.wheelRotation>0?-1.f:1.f);
        return true;
    }
    if ((event.type!=MET_ButtonPress && event.type!=MET_ButtonDClick) || event.keyCode!=1) return false;
    auto* target=Scrollable();
    if (!target) return true;
    const bool vertical=mAxis==MSA_Vert;
    const float first=vertical?mTop.Get():mRight.Get();
    const float last=vertical?mBottom.Get():mLeft.Get();
    const float point=vertical?event.y:event.x;
    target=Scrollable();
    if (!target) return true;
    const auto range=target->GetScrollValues(mAxis);
    auto extent=range[1]>range[0]?Project(first,last,range):std::array<float,2>{first,last};
    if (first>point) return true;
    if (extent[0]>point) {
        if (auto* current=Scrollable()) current->ScrollPages(mAxis,-1);
    } else if (extent[1]>point) {
        mDragStart=point;
        mDragTop=range[2];
        MAUI_SetDragger(mRootFrame,this,&event);
    } else if (last>point) {
        if (auto* current=Scrollable()) current->ScrollPages(mAxis,1);
    }
    return true;
}

void CMauiScrollbar::OnMove(const MauiEvent& event) {
    auto* target=Scrollable();
    if (!target) return;
    const float delta=(mAxis==MSA_Vert?event.y:event.x)-mDragStart;
    const auto range=target->GetScrollValues(mAxis);
    // Both axes use the vertical span. The x87 quotient rounds before
    // the single-precision multiply and add.
    const long double bottom=mBottom.Get(),top=mTop.Get();
    const float scale=float((static_cast<long double>(range[1])-range[0])/(bottom-top));
    if (auto* current=Scrollable()) current->ScrollSetTop(mAxis,scale*delta+mDragTop);
}
} // namespace Moho
