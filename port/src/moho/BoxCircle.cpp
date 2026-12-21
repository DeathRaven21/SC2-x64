#include "BoxCircle.h"
#include "MinimumDistance.h"
#include <limits>

namespace Moho::draw {

Distance2f::Distance2f() : mTime(std::numeric_limits<float>::max()) {
    SetDifferenceStep(.001f);
}
void Distance2f::SetDifferenceStep(float step) {
    mStep=step>0 ? step : .001f;
    mInvStep=float(.5/mStep);
}
float Distance2f::GetDerivative(float t,Vec v0,Vec v1) const {
    const float after=Get(t+mStep,v0,v1);
    const float before=Get(t-mStep,v0,v1);
    return float((double(after)-before)*mInvStep);
}
float Distance2f::GetDerivativeSquared(float t,Vec v0,Vec v1) const {
    const float distance=Get(t,v0,v1);
    return float(2.*distance*GetDerivative(t,v0,v1));
}
float Distance2f::Get(float first,float last,Vec v0,Vec v1) {
    return MinimumDistance(*this,mTime,first,last,v0,v1,false);
}
float Distance2f::GetSquared(float first,float last,Vec v0,Vec v1) {
    return MinimumDistance(*this,mTime,first,last,v0,v1,true);
}

namespace {
Point2 Translated(Point2 point,float t,Point2 velocity) {
    return {velocity.x*t+point.x,velocity.y*t+point.y};
}

Box2f Translated(const Box2f& box,float t,Point2 velocity) {                   // 0xdd6c60
    return {Translated(box.center,t,velocity),{box.axis[0],box.axis[1]},
            {box.extent[0],box.extent[1]}};
}
}

float DistVector2Box2::Get(float time,Point2 v0,Point2 v1) const {
    const auto point=Translated(mPoint,time,v0);
    const auto box=Translated(mBox,time,v1);
    return float(DistVector2Box2(point,box).Get());
}
float DistVector2Box2::GetSquared(float time,Point2 v0,Point2 v1) const {
    const auto point=Translated(mPoint,time,v0);
    const auto box=Translated(mBox,time,v1);
    return DistVector2Box2(point,box).GetSquared();
}
float DistVector2Box2::GetSquared() {
    const Point2 diff=mPoint-mBox.center;
    float square=0;
    float closest[2];
    for (int i=0;i<2;++i) {
        const auto axis=mBox.axis[i];
        const float value=float(double(diff.x)*axis.x+double(diff.y)*axis.y);
        const float e=mBox.extent[i];
        closest[i]=value;
        float delta;
        if (value< -e) {
            closest[i]=-e;
            delta=value+e;
        } else if (value>e) {
            closest[i]=e;
            delta=value-e;
        } else continue;
        square=float(double(delta)*delta+square);
    }
    mClosest[0]=mPoint;
    mClosest[1]=mBox.center;
    for (int i=0;i<2;++i)
        mClosest[1]=Translated(mClosest[1],closest[i],mBox.axis[i]);
    return square;
}

bool IntrBox2Circle2::Test() const {
    const float distance=float(DistVector2Box2(mCircle.center,mBox).Get());
    return mCircle.radius>=distance;
}
namespace {
double Product(Point2 a,Point2 b) {
    return double(a.x)*b.x+double(a.y)*b.y;
}
float Project(Point2 a,Point2 b) {
    return float(Product(a,b));
}
float Determinant(Point2 a,Point2 b) {
    return float(double(a.x)*b.y-double(a.y)*b.x);
}
float VertexContact(Point2 delta,Point2 velocity,float radiusSq) {
    const float a=Project(velocity,velocity),b=Project(delta,velocity);
    const float c=float(Product(delta,delta)-radiusSq);
    const float discriminant=float(double(b)*b-double(a)*c);
    const float inv=float(1./Sqrt(std::fabs(discriminant)));
    return float(double(c)*inv/(1.-double(b)*inv));
}
Point2 Swap(Point2 a) { return {a.y,a.x}; }

// Work in the box's local frame with the center left of the box. A circle
// starting below the left vertex may cross the side or reach the far vertex.
bool Side(Point2 c,Point2 v,Point2 e,float r,bool fromCorner,float& time,Point2& hit) {
    const float dx=c.x+e.x,gap=dx+r;
    if (!fromCorner && gap>=0) {
        time=0;
        return false;
    }
    if (v.x<=0) return false;

    const bool down=v.y<0;
    const Point2 d{dx,down ? c.y+e.y : c.y-e.y};
    const float cross=Determinant(v,d),r2=r*r;
    if ((down ? cross<=0 : cross>=0) && double(cross)*cross>double(r2)*Project(v,v))
        return false;

    hit.x=-e.x;
    if (down ? cross<r*v.y : cross>r*v.y) {
        time=VertexContact(d,v,r2);
        hit.y=down ? -e.y : e.y;
    } else {
        // The corner fallback keeps the sum with the radius on the x87.
        time=float(-(fromCorner ? double(dx)+r : double(gap))/v.x);
        hit.y=float(double(time)*v.y+c.y);
    }
    return true;
}

bool Corner(Point2 c,Point2 v,Point2 e,float r,float& time,Point2& hit) {
    const Point2 d{c.x+e.x,c.y+e.y};
    const float r2=r*r;
    if (float(Product(d,d)-r2)<=0) {
        time=0;
        return false;
    }
    if (Project(d,v)>=0) return false;
    const float cross=Determinant(v,d);
    if (cross>=0) {
        if (cross>r*v.y) return Side(c,v,e,r,true,time,hit);
    } else if (-cross>r*v.x) {
        if (!Side(Swap(c),Swap(v),Swap(e),r,true,time,hit)) return false;
        hit=Swap(hit);
        return true;
    }
    time=VertexContact(d,v,r2);
    hit={-e.x,-e.y};
    return true;
}
}

bool IntrBox2Circle2::Find(float,Point2 boxVelocity,Point2 circleVelocity) {
    // 0xdaa1c0 leaves its time limit unused. Only the center-inside case
    // returns Other. Initial overlap on an exterior side or vertex fails.
    const Point2 delta=mCircle.center-mBox.center,velocity=circleVelocity-boxVelocity;
    const Point2 e{mBox.extent[0],mBox.extent[1]};
    Point2 c{Project(delta,mBox.axis[0]),Project(delta,mBox.axis[1])};
    Point2 v{Project(velocity,mBox.axis[0]),Project(velocity,mBox.axis[1])};
    const bool highX=c.x>e.x,highY=c.y>e.y;
    if (highX) { c.x=-c.x; v.x=-v.x; }
    if (highY) { c.y=-c.y; v.y=-v.y; }
    const bool outsideX=c.x< -e.x,outsideY=c.y< -e.y;
    if (!outsideX && !outsideY) {
        mTime=0;
        mType=Other;
        mPoint=mCircle.center;
        return true;
    }
    Point2 hit{};
    mType=Empty;
    if (outsideX && outsideY) {
        if (!Corner(c,v,e,mCircle.radius,mTime,hit)) return false;              // 0xdaa610
    } else if (outsideX) {
        if (!Side(c,v,e,mCircle.radius,false,mTime,hit)) return false;          // 0xdaaa60
    } else {
        if (!Side(Swap(c),Swap(v),Swap(e),mCircle.radius,false,mTime,hit)) return false;
        hit=Swap(hit);
    }
    if (highX) hit.x=-hit.x;
    if (highY) hit.y=-hit.y;
    mType=Point;
    mPoint=Translated(Translated(mBox.center,hit.x,mBox.axis[0]),hit.y,mBox.axis[1]);
    return true;
}

} // namespace Moho::draw
