#include "DebugDraw.h"
#include "SimPrecision.h"
#include "../gpg/FloatMath.h"
#include <algorithm>

namespace Moho::draw {
namespace {
using Vec=gpg::Vector3;
constexpr float tau=6.283185482025146484375f;
constexpr float step=0.1f;

int Truncate(float value) {
    return value>=-0x1p31f && value<0x1p31f ? int(value) : INT32_MIN;
}
Vec Load(Vec v) {
    return {gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)};
}
Rotation FromZ(Vec normal) { return Rotation::Between({0,0,1},Load(normal),{1,0,0}); }
}

// The grid subdivides by ten. The height map supplying each tile's culling
// range subdivides by two.
int GridStep(unsigned level) {                                                 // 0x72cf80, 0x730d80
    unsigned n=1,factor=10;
    while (level) {
        if (level&1) n*=factor;
        level>>=1;
        factor*=factor;
    }
    return int(n);
}

Vec HeightField::Point(int x,int z) const {
    float y=0;
    if (data && width>0 && height>0) {
        auto row=std::clamp(z,0,height-1);
        auto col=std::clamp(x,0,width-1);
        y=data[std::size_t(row)*width+col]*(1.f/128);
    }
    return {float(x),y,float(z)};
}

double HeightField::Sample(float x,float z) const {
    if (!data || width<=0 || height<=0) return 0;
    int ix=Truncate(std::floor(x)),iz=Truncate(std::floor(z));
    float fx=x-float(ix),fz=z-float(iz);
    // 0x455747 interpolates along Z and then X on the x87 stack.
    auto sample=[&](auto scale) {
        auto value=[&](int col,int row) {
            auto offset=std::size_t(std::clamp(row,0,height-1))*width+std::clamp(col,0,width-1);
            return data[offset]*scale;
        };
        auto interpolate=[&](int col) {
            auto first=value(col,iz);
            return (value(col,iz+1)-first)*fz+first;
        };
        auto a=interpolate(ix);
        return (interpolate(ix+1)-a)*fx+a;
    };
    return SimPrecision::Single() ? sample(1.f/128.f) : sample(1./128.);
}

// 0x457eb0, 0x458b00. The original copies the six coordinates via x87.
void DebugDraw::Line(Vec start,Vec end,Color first,Color last) {
    lines.push_back({Load(start),Load(end),first,last});
}

void DebugDraw::TerrainLine(Point2 start,Point2 end,Color color,const HeightField& terrain) {
    Point2 delta=end-start;
    delta.x*=step;
    delta.y*=step;
    Vec p{start.x,float(terrain.Sample(start.x,start.y)),start.y};
    for (int i=0;i<10;++i) {
        start.x+=delta.x;
        start.y+=delta.y;
        // Only the upper edge terminates the line. Negative coordinates
        // are drawn with heights clamped to the map's lower edge.
        if (Truncate(start.x)>=terrain.width || Truncate(start.y)>=terrain.height) return;
        Vec q{start.x,float(terrain.Sample(start.x,start.y)),start.y};
        Line(p,q,color);
        p=q;
    }
}

void DebugDraw::Ellipse(Vec center,Vec x,Vec y,Color color,unsigned segments) {
    auto p=center+x;
    for (std::uint64_t i=1;i<=segments;++i) {
        double angle=double(i)*tau/float(segments);
        auto s=Sine(angle);
        Vec offset{float(s*y.x),float(s*y.y),float(s*y.z)};
        auto q=center+x*float(Cosine(angle))+offset;
        Line(p,q,color);
        p=q;
    }
}

void DebugDraw::Circle(Vec center,Vec normal,float radius,Color color,unsigned segments) {
    auto q=FromZ(normal);
    Ellipse(center,q.Rotate({radius,0,0}),q.Rotate({0,radius,0}),color,segments);
}

void DebugDraw::Sphere(Vec center,Vec normal,float radius) {
    auto q=FromZ(normal);
    auto x=q.Rotate({1,0,0}),y=q.Rotate({0,1,0});
    for (int i=0;i<4;++i) {
        double angle=double(i)*(tau/8);
        Circle(center,x*float(Cosine(angle))+y*float(Sine(angle)),radius,0xff0000ff,24);
    }
    for (int i=1;i<4;++i) {
        double angle=double(i)*(tau/8);
        Vec p=center+normal*float(Cosine(angle)*radius);
        Circle(p,normal,float(Sine(angle)*radius),0xff0000ff,24);
    }
}

void DebugDraw::Axes(Vec center,const Rotation& q,float length) {
    Line(center,center+q.Rotate({length,0,0}),0xffff0000);
    Line(center,center+q.Rotate({0,length,0}),0xff00ff00);
    Line(center,center+q.Rotate({0,0,length}),0xff0000ff);
}

void DebugDraw::WireBox(const Box& box,Color color) {
    auto x=box.axes[0]*box.extent.x,y=box.axes[1]*box.extent.y,z=box.axes[2]*box.extent.z;
    Vec corners[2][4];
    for (int i=0;i<2;++i) {
        auto center=i ? box.center+x : box.center-x;
        auto& face=corners[i];
        face[0]=center-y-z;
        face[1]=center-y+z;
        face[2]=center+y+z;
        face[3]=center+y-z;
        for (int j=0;j<4;++j) Line(face[j],face[(j+1)%4],color);
    }
    for (int j=0;j<4;++j) Line(corners[0][j],corners[1][j],color);
}

void DebugDraw::Grid(Vec origin,Vec x,Vec y,Point2 spacing,GridSize count,Color color) {
    Vec dx=x*(float(count.x)*spacing.x),dy=y*(float(count.y)*spacing.y);
    for (std::int64_t i=0;i<=count.x;++i) {
        Vec p=origin+x*(float(i)*spacing.x);
        Line(p,p+dy,color);
    }
    for (std::int64_t i=0;i<=count.y;++i) {
        Vec p=origin+y*(float(i)*spacing.y);
        Line(p,p+dx,color);
    }
}

void DebugDraw::TerrainGrid(Point2 start,Point2 end,Point2 spacing,Color color,const HeightField& terrain) {
    for (float x=start.x;x<=end.x;) {
        TerrainLine({x,start.y},{x,end.y},color,terrain);
        if (!(x+spacing.x>x)) break;
        x+=spacing.x;
    }
    for (float y=start.y;y<=end.y;) {
        TerrainLine({start.x,y},{end.x,y},color,terrain);
        if (!(y+spacing.y>y)) break;
        y+=spacing.y;
    }
}

void DebugDraw::Trajectory(Vec start,Vec end,float angle,float speed,float gravity,Color color) {
    Vec direction{end.x-start.x,0,end.z-start.z};
    float horizontal=float(Cosine(angle)*speed);
    float duration=float(Sqrt(direction.x*direction.x+direction.z*direction.z)/horizontal);
    if (!std::isfinite(duration)) return;
    Normalize(direction);
    float vertical=float(Sine(angle)*speed);
    Vec p=start;
    for (float t=step;t<=duration;t+=step) {
        Vec q=start+direction*(t*horizontal);
        q.y+=(t*(gravity*.5f)+vertical)*t;
        Line(p,q,color);
        p=q;
        if (!(t+step>t)) break;
    }
}

void DebugDraw::Trajectory(Vec start,Vec end,Vec velocity,Vec acceleration) {
    Vec d=end-start;
    float distance=float(Sqrt(d.z*d.z+d.x*d.x));
    double duration=distance/Sqrt(velocity.z*velocity.z+velocity.x*velocity.x);
    if (!(duration>=1) || duration>INT32_MAX) return;
    for (std::int64_t i=1;float(i)<=float(duration);++i) {
        Vec next=acceleration+velocity;
        Vec position=start+(velocity+next)*.5f;
        Line(start,position,0xff00ffff);
        start=position;
        velocity=next;
    }
}

void DebugDraw::AddQuad(Vec a,Vec b,Vec c,Vec d,Color color) {
    quads.push_back({{Load(a),Load(b),Load(c),Load(d)},color});               // 0x72f3b0
}

void DebugDraw::AddWorldText(Vec origin,Vec x,Vec y,const char* text,int height,Color color) {
    worldText.push_back({Load(origin),Load(x),Load(y),text,height,color});
}

void DebugDraw::Clear() {
    lines.clear();
    worldText.clear();
    labels.clear();
    quads.clear();
    // 0x457e00 leaves the +0x30 screen text queue untouched.
}

} // namespace Moho::draw
