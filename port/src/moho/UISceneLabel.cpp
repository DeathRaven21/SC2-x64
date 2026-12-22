#include "UISceneLabel.h"
#include <algorithm>
#include <climits>
#include <cmath>

namespace Moho::ui {
namespace {
int Integer(float n) { return n>=-0x1p31f && n<0x1p31f?int(n):INT_MIN; }
int Round(float n) { return Integer(std::nearbyint(n)); }
int Add(int a,int b) { return int(unsigned(a)+unsigned(b)); }
int Span(int start,int end) { return int(unsigned(end)-unsigned(start)); }
} // namespace

int SceneLabel::PageSize(int pixels) {
    if (!height) return 0;
    auto fit=unsigned(Integer(std::floor(float(pixels)/height)));
    auto count=unsigned(lines.size());
    if (fit>count) {
        first=0;
        return int(count);
    }
    if (unsigned(first)+fit>count) first=int(count-fit);
    return int(fit);
}

std::array<float,4> SceneLabel::Range(int pixels) {
    float start=float(first);
    int count=PageSize(pixels);
    return {0,float(lines.size()),start,float(Add(first,count))};
}

void SceneLabel::ScrollLines(int pixels,float delta) {
    int fit=PageSize(pixels);
    first=std::clamp(Add(first,Round(delta)),0,int(lines.size())-fit);
}

void SceneLabel::ScrollPages(int pixels,float delta) {
    int fit=PageSize(pixels);
    float step=float(double(fit)*delta);
    first=std::clamp(Add(first,Round(step)),0,int(lines.size())-fit);
}

void SceneLabel::ScrollTo(int pixels,float line) {
    int fit=PageSize(pixels);
    first=std::clamp(Round(line),0,int(lines.size())-fit);
}

void SceneLabel::Draw(const Element& label,const Measure& width,const Emit& emit) const {
    if (!height) return;
    for (int i=0;i<int(lines.size());++i) if (i>=first)
        DrawLine(label,lines[i],Span(first,i),width,emit);
}

void SceneLabel::DrawLine(const Element& label,const std::string& line,int index,
                          const Measure& width,const Emit& emit) const {
    const auto& r=label.rect;
    const auto& s=label.style;
    const int pixels=Span(r.y0,r.y1);
    const char* value=line.c_str();
    float x=float(r.x0),y=float(r.y0)+ascent;
    if (s.horizontal==1)
        x+=float(Round(float(Span(r.x0,r.x1))*.5f-width(value)*.5f));
    else if (s.horizontal==2) x=float(r.x1)-width(value);

    if (scrolling) {
        y=float(r.y1)-height-float(Round(speed*height*elapsed))+float(index)*height;
        if (y>float(r.y1) || float(r.y0)>y-height) return;
    } else {
        if (s.vertical==1) {
            float offset=float(Round(float(pixels)*.5f-float(lines.size())*height*.5f));
            y+=float(index)*height+offset;
        } else if (s.vertical==2) y=float(r.y1)-float(int(lines.size())-index)*height;
        else if (s.vertical==0) y+=float(index)*height;
        if (index>=Integer(std::floor(float(pixels)/height))) return;
    }
    if (s.shadow) emit(value,x+1,y+1,s.color&0xff000000u);
    emit(value,x,y,s.color);
}
} // namespace Moho::ui