#include "UISceneNavigation.h"
#include "PathSearch.h"
#include "RayBox2.h"
#include <limits>
#include <string_view>

namespace Moho::ui {
namespace {
struct Pixel { int x,y; };
int Add(int a,int b) { return int(unsigned(a)+unsigned(b)); }
int Sub(int a,int b) { return int(unsigned(a)-unsigned(b)); }
Pixel Anchor(gpg::Rect2i r,int align) {
    if (align==0) return {r.x0,r.y0};
    if (align==2) return {Add(r.x0,Sub(r.x1,r.x0)/2),Add(r.y0,Sub(r.y1,r.y0)/2)};
    return {};
}
float Angle(int y,int x) {
    float result;
    __asm__ volatile("fildl %1\n\tfildl %2\n\tfpatan\n\tfstps %0"
                     : "=m"(result) : "m"(y),"m"(x) : "st");
    return result;
}
struct Nearest {
    Element* item=nullptr;
    int limit=std::numeric_limits<int>::max();
    void Visit(Element* widget,draw::Point2 origin,Pixel pos) {
        float x=origin.x-float(pos.x),y=origin.y-float(pos.y);
        double distance=draw::Sqrt(x*x+y*y);
        if (distance<limit) {
            // Distance stays on the x87 stack for the comparison. The
            // new bound is stored as float, then truncated to an integer.
            auto rounded=float(distance);
            limit=rounded<0x1p31f?int(rounded):std::numeric_limits<int>::min();
            item=widget;
        }
    }
};
} // namespace

unsigned ControlType(Kind kind) {
    // Fourth argument to the base constructor at 0xb115c0, in scene
    // table order from 0xb20119 through 0xb20cee.
    constexpr unsigned types[]{2,3,4,5,9,6,7,10,11,12,13,16,14,15,17,8,18};
    return unsigned(kind)<std::size(types)?types[unsigned(kind)]:0;
}

Element* Navigate(Element* from,unsigned filter,int dx,int dy,float degrees,
                  int anchor,bool preferRay) {
    if (!from || !from->parent) return nullptr;
    auto origin=Anchor(from->rect,anchor);
    int vertical=Sub(0,dy);
    SCoordsVec2 direction{float(dx),float(vertical)};
    NormalizePathDirection(direction);
    draw::Ray2f ray{{float(origin.x),float(origin.y)},{direction.x,direction.z}};
    Nearest angle,hit;
    constexpr float pi=3.1415927f;
    const float tolerance=degrees*.5f*.017453292f;
    const auto heading=Angle(vertical,dx);
    for (auto* control:from->parent->children) {
        // Scene::Load only links elements owned by this scene.
        auto* widget=static_cast<Element*>(control);
        if ((filter && ControlType(widget->kind)!=filter) || from==widget ||
            !widget->visible || widget->secondary) continue;
        const auto& r=widget->rect;
        auto pos=Anchor(r,anchor);
        if (preferRay) {
            auto box=draw::MakeBox2({float(pos.x),float(pos.y)},{1,0},{0,1},
                                    float(Sub(r.x1,r.x0))*.5f,float(Sub(r.y1,r.y0))*.5f);
            if (draw::IntrRay2Box2(ray,box).Find()) hit.Visit(widget,ray.origin,Anchor(r,2));
        }
        float a=Angle(Sub(pos.y,origin.y),Sub(pos.x,origin.x));
        float facing=heading;
        if (a-tolerance<pi && pi<a+tolerance && facing<0) facing+=2*pi;
        if (facing-tolerance<=a && a<=facing+tolerance) angle.Visit(widget,ray.origin,pos);
    }
    if (hit.item) return hit.item;
    return angle.item?angle.item:from;
}

void PlaceTooltip(Control& tip,const Control& anchor,const gpg::Rect2i& viewport,
                  bool below,int alignment) {
    auto a=anchor.rect,t=tip.rect;
    int width=Sub(t.x1,t.x0),height=Sub(t.y1,t.y0);
    gpg::Rect2i r{};
    if (alignment>=0 && alignment<=2) {
        if (alignment==2) r.x0=Add(a.x0,Sub(Sub(a.x1,a.x0)/2,width/2));
        else r.x0=alignment?Sub(a.x1,width):a.x0;
        r.x1=Add(r.x0,width);
        r.y0=Sub(a.y0,height);
        r.y1=a.y0;
    }
    if (r.x0<viewport.x0) {
        r.x1=Add(r.x1,Sub(viewport.x0,r.x0));
        r.x0=viewport.x0;
    }
    if (r.x1>viewport.x1) {
        r.x0=Sub(r.x0,Sub(r.x1,viewport.x1));
        r.x1=viewport.x1;
    }
    if (below || r.y0<viewport.y0) {
        r.y0=a.y1;
        r.y1=Add(r.y0,height);
    }
    tip.SetRect(r,true);
}

void SetVisibleByName(const std::vector<Element*>& elements,
                      const std::string& substring,bool visible) {
    for (auto* e:elements)
        if (std::string_view(e->name.c_str()).find(substring)!=std::string_view::npos)
            e->SetVisible(visible);
}
} // namespace Moho::ui
