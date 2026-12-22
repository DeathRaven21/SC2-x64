#include "ShadowFit.h"
#include "gpg/MatrixInverse.h"
#include <algorithm>
#include <cfloat>
#include <cmath>

namespace Moho::draw::shadow {
namespace {
using gpg::Vector3;
using gpg::Matrix3;
using gpg::Matrix4;
using Wide=long double;

Point2 Add(Point2 p,Point2 q) { return {p.x+q.x,p.y+q.y}; }
Point2 Scale(Point2 p,float f) { return {p.x*f,p.y*f}; }
float Dot(Point2 a,Point2 b) { return a.x*b.x+a.y*b.y; }
float Det(Point2 a,Point2 b) { return a.x*b.y-a.y*b.x; }
float Eval(Vector3 row,Point2 p) { return row.x*p.x+row.y*p.y+row.z; }
Point2 Direction(Point2 delta) {
    float length=float(Sqrt(Dot(delta,delta)));
    return length>1.e-6f ? Scale(delta,1.f/length) : Point2{};
}
Wide Distance(Point2 p,Point2 a,Point2 b) {
    return std::fabs(Line{a,b}.SignedDistance(p));
}

// The two intersections have different evaluation orders in the original.
// Preserve the products used when constructing the center line and edges.
enum class Cut { NearAxis,FarAxis,NearCorner,FarCorner };

template<Cut cut>
Point2 Intersect(Point2 a,Point2 b,Point2 c,Point2 d) {
    constexpr bool axis=cut==Cut::NearAxis || cut==Cut::FarAxis;
    constexpr bool near=cut==Cut::NearAxis || cut==Cut::NearCorner;
    float u=(a.x-b.x)*(c.y-d.y),v=b.y*(c.x-d.x),w=a.y*(d.x-c.x);
    float inv=1.f/(axis ? u+v+w : w+v+u);
    float x=(b.y*c.x-c.x*d.y-b.y*d.x+d.x*c.y)*a.x;
    x+=near ? w*b.x : a.y*b.x*(d.x-c.x);
    if constexpr (axis) x=x-b.x*d.x*c.y+b.x*c.x*d.y;
    else if constexpr (near) x=x-c.y*d.x*b.x+d.y*c.x*b.x;
    else x=x-b.x*c.y*d.x+b.x*d.y*c.x;
    float y=((c.y-d.y)*a.x-d.x*c.y+c.x*d.y)*b.y+
            ((d.y-c.y)*b.x+(d.x*c.y-c.x*d.y))*a.y;
    return {x*inv,y*inv};
}

Point2 XY(Vector3 p) { return {p.x,p.y}; }
} // namespace

Line Line::Perpendicular() const {
    auto d=b-a;
    return {a,Add(a,{-d.y,d.x})};
}
Line Line::Through(Point2 p) const { return {p,Add(p,b-a)}; }

double Line::SignedDistance(Point2 p) const {
    auto d=b-a;
    // 0xa09d65 spills the signed numerator to a float before the x87 divide.
    float cross=float((double(a.y)-p.y)*d.x-(double(a.x)-p.x)*d.y);
    return cross/Sqrt(Dot(d,d));
}

bool Line::Crossing(Line other,Point2& out) const {
    // Parallel and coincident lines also return true, leaving the division's
    // infinity or NaN in the result.
    out=Intersect<Cut::NearAxis>(a,b,other.a,other.b);
    return true;
}

float Orientation(Point2 a,Point2 b,Point2 origin) {
    return Det(a-origin,b-origin);
}

bool Before(Point2 p,Point2 q) {
    return std::fabs(p.x-q.x)<FLT_EPSILON ? p.y>q.y : p.x>q.x;
}

Point2 Intersection(Point2 a,Point2 b,Point2 c,Point2 d) {
    // The trapezoid apex uses a determinant form with a different order
    // of operations from the center line and edge crossings.
    Point2 x=b-a,y=c-d;
    return Scale(Scale(x,Det(c,d))-Scale(y,Det(b,a)),1.f/Det(y,x));
}

Hull Silhouette(const Points& input) {
    Points sorted=input;
    // Eight-element stable insertion sort. For almost equal X use Y as
    // the tie breaker, as in the x86 small-range sort.
    for (unsigned i=1;i<8;++i) {
        auto p=sorted[i];
        unsigned j=i;
        while (j) {
            auto q=sorted[j-1];
            if (!Before(p,q)) break;
            sorted[j]=q;
            --j;
        }
        sorted[j]=p;
    }
    Hull result{};
    auto& n=result.count;
    auto& out=result.points;
    unsigned path[9]{};
    bool removed[8]{};
    removed[0]=true;
    auto extend=[&](unsigned index,unsigned base) {
        while (n>base+1) {
            auto a=sorted[path[n-2]],b=sorted[path[n-1]];
            float cross=Orientation(b,sorted[index],a);
            if (cross<0 && std::fabs(cross)>=FLT_EPSILON) break;
            removed[path[--n]]=true;
        }
        path[n++]=index;
    };
    for (unsigned i=0;i<8;++i) extend(i,0);
    unsigned top=n-1;
    for (int i=6;i>=0;--i) if (removed[i]) extend(unsigned(i),top);
    --n;
    for (unsigned i=0;i<n;++i) out[i]=sorted[path[i]];
    return result;
}

Point2 Hull::Farthest(Point2 a,Point2 b) const {
    auto d=b-a;
    float inv=float(1.L/std::sqrt(Wide(Dot(d,d))));
    float best=0;
    unsigned selected=0;
    for (unsigned i=0;i<count;++i) {
        auto delta=a-points[i];
        float dist=std::fabs(Det(d,delta)*inv);
        if (dist>best) { best=dist; selected=i; }
    }
    return points[selected];
}

float Hull::Area() const {
    auto area=[&](unsigned i) {
        auto a=points[0],b=points[i],c=points[i+1];
        return std::fabs(((Wide(b.x)-a.x)*(Wide(c.y)-a.y)-
                          (Wide(b.y)-a.y)*(Wide(c.x)-a.x))*.5L);
    };
    Wide odd=0;
    float even=0;
    unsigned i=1;
    for (;i+2<count;i+=2) {
        odd+=area(i);
        even=float(even+area(i+1));
    }
    float total=even+float(odd);
    return i+1<count ? total+float(area(i)) : total;
}

Matrix3 Trapezoid(Point2 a,Point2 b,Point2 c,Point2 d) {
    Point2 half=Scale(b-a,.5f);
    Point2 apex=Intersection(b,d,c,a);
    Vector3 x{half.x,half.y,-(apex.y*half.y+apex.x*half.x)};
    Vector3 y{half.y,-half.x,-(-half.x*apex.y+apex.x*half.y)};
    float shear=-(Eval(x,b)+Eval(x,a))/(Eval(y,a)+Eval(y,b));
    x=x+y*shear;
    x=x*(1.f/Eval(x,b));
    Vector3 w=y*(1.f/Eval(y,b));
    y={w.x,w.y,w.z+1.f};
    float shift=(Eval(y,b)/Eval(w,b)+Eval(y,c)/Eval(w,c))*-.5f;
    y={(shift+1.f)*w.x,w.y*shift+w.y,w.z*shift+y.z};
    y=y*((-1.f/Eval(y,c))*Eval(w,c));
    return {{{x.x,x.y,x.z},{y.x,y.y,y.z},{w.x,w.y,w.z}}};
}

Matrix4 TrapezoidMatrix(Point2 a,Point2 b,Point2 c,Point2 d) {
    const auto m=Trapezoid(a,b,c,d);
    Matrix4 result{};
    for (int i=0;i<3;++i)
        for (int j=0;j<3;++j) result.row[j][i]=m.row[i][j];
    result.row[3][3]=1;
    return result;
}

Matrix3 Fit::Project(const Points& corners,float percent) const {
    Wide len=Distance(farA,nearA,nearB);
    float goal=-(percent*2.f*.01f-1.f);
    float slide=float((1.L+goal)*len*width/(len-(Wide(width)+width)-goal*len)+offset);
    Point2 n;
    Line{nearA,nearB}.Crossing({centerNear,centerFar},n);
    auto f=Intersect<Cut::FarAxis>(farA,farB,centerNear,centerFar);
    auto axis=f-n;
    Point2 apex=Add(n,Scale(axis,float(-Wide(slide)/std::sqrt(Wide(Dot(axis,axis))))));
    auto back=Direction(apex-n);
    float left=FLT_MAX,right=FLT_MAX;
    unsigned l=0,r=0;
    for (unsigned i=4;i<8;++i) {
        auto p=corners[i];
        float angle=-Dot(Direction(p-apex),back);
        if (Det(p-n,axis)<0) {
            if (angle<right) { r=i;right=angle; }
        } else if (angle<left) { l=i;left=angle; }
    }
    return Trapezoid(Intersect<Cut::NearCorner>(nearA,nearB,apex,corners[l]),Intersect<Cut::NearCorner>(nearA,nearB,apex,corners[r]),
                     Intersect<Cut::FarCorner>(farA,farB,apex,corners[l]),Intersect<Cut::FarCorner>(farA,farB,apex,corners[r]));
}

Matrix4 Warp(const Matrix4& light,const Matrix4& full,const Matrix4& focus,
             Vector3 eye,float nearZ,int size,float percent) {
    Matrix4 result{};
    for (int i=0;i<4;++i) result.row[i][i]=1.f;
    Matrix4 inv,close;
    if (size<8 || !gpg::gal::InvertMatrix(full.row,inv.row) ||
        !gpg::gal::InvertMatrix(focus.row,close.row)) return result;

    constexpr Vector3 ndc[]={{-1,1,0},{1,1,0},{1,-1,0},{-1,-1,0},
                             {-1,1,1},{1,1,1},{1,-1,1},{-1,-1,1}};
    Points corners,inner;
    Vector3 world[8];
    for (unsigned i=0;i<8;++i) {
        world[i]=ProjectPoint(inv,ndc[i]);
        corners[i]=XY(ProjectPoint(light,world[i]));
        inner[i]=XY(ProjectPoint(light,ProjectPoint(close,ndc[i])));
    }
    auto fullHull=Silhouette(corners);
    auto focusHull=Silhouette(inner);
    auto n=XY(ProjectPoint(light,(world[0]+world[2])*.5f));
    auto f=XY(ProjectPoint(light,(world[4]+world[6])*.5f));
    Point2 delta=n-XY(ProjectPoint(light,eye));
    float offset=float(Sqrt(Dot(delta,delta)));

    auto across=Line{n,f}.Perpendicular();
    auto [farA,farB]=across.Through(fullHull.Farthest(n,across.b));
    auto [nearA,nearB]=Line{farA,farB}.Through(fullHull.Farthest(farA,farB));
    auto width=float(Distance(focusHull.Farthest(nearA,nearB),nearA,nearB));
    Fit fit{nearA,nearB,farA,farB,n,f,width,offset};
    float best=0;
    float step=100.f/(size/8);
    for (float p=std::min(percent+nearZ*.1f,100.f);p>=0;p-=step) {
        auto m=fit.Project(corners,p);
        auto area=focusHull;
        for (unsigned i=0;i<area.count;++i) {
            auto v=area.points[i];
            float w=Eval(m.row[2],v);
            area.points[i]=w==0 ? Point2{FLT_MAX,FLT_MAX} :
                           Scale({Eval(m.row[0],v),Eval(m.row[1],v)},1.f/w);
        }
        auto value=area.Area();
        if (best-1.e-6f>value) break;
        if (!std::isfinite(value)) break;
        best=value;
        auto& x=m.row[0];
        auto& y=m.row[1];
        auto& w=m.row[2];
        result={{{x.x,y.x,0,w.x},{x.y,y.y,0,w.y},{0,0,1,0},{x.z,y.z,0,w.z}}};
    }
    return result;
}
} // namespace Moho::draw::shadow
