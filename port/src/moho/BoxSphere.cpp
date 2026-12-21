#include "BoxSphere.h"

namespace Moho::draw {
namespace {
using Vec=gpg::Vector3;

Vec Local(const Box3f& box,Vec diff) {
    return {float(Dot(diff,box.axis[0])),float(Dot(diff,box.axis[1])),float(Dot(diff,box.axis[2]))};
}

double Sq(float x) { return double(x)*x; }
double DotXYZ(Vec a,Vec b) {
    return double(a.x)*b.x+double(a.y)*b.y+double(a.z)*b.z;
}
float At(float x,float t,float v) { return float(x+double(t)*v); }

float Root(float constant,float linear,float speedSq) {
    const float discriminant=float(Sq(linear)-double(speedSq)*constant);
    const float inv=float(1./Sqrt(std::fabs(discriminant)));                   // 0x543cd0, 0x543f00
    return float(double(constant)*inv/(1.-double(linear)*inv));
}

Vec SwapXZ(Vec a) { return {a.z,a.y,a.x}; }
Vec SwapXY(Vec a) { return {a.y,a.x,a.z}; }
Vec SwapYZ(Vec a) { return {a.x,a.z,a.y}; }
Vec YZX(Vec a) { return {a.y,a.z,a.x}; }
} // namespace

bool IntrBox3Sphere3::Test() const {
    auto p=Local(mBox,mSphere.center-mBox.center);
    int n=0;
    float last=0;
    double sum=0;
    for (int i=0;i<3;++i) {
        float x=std::fabs(p[i]);
        if (x<=mBox.extent[i]) continue;
        last=x-mBox.extent[i];
        sum+=Sq(last);
        ++n;
    }
    if (!n) return true;
    if (n==1) return mSphere.radius>=last;
    return mSphere.radius*mSphere.radius>=sum;
}

bool IntrBox3Sphere3::Find(float maxTime,Vec boxVelocity,Vec sphereVelocity) {
    const auto e=mBox.extent;
    auto c=Local(mBox,mSphere.center-mBox.center);
    auto v=Local(mBox,sphereVelocity-boxVelocity);
    Vec sign{1,1,1};
    for (int i=0;i<3;++i)
        if (c[i]<0) {
            c[i]=-c[i];
            v[i]=-v[i];
            sign[i]=-1;
        }

    int code;
    Vec p{};
    if (c.x>e.x) {
        if (c.y>e.y) {
            if (c.z>e.z) code=Vertex(e,c,v,p);
            else {
                code=Edge(SwapYZ(e),SwapYZ(c),SwapYZ(v),p,true);
                p=SwapYZ(p);
            }
        } else if (c.z>e.z) code=Edge(e,c,v,p,true);
        else {
            code=Face(YZX(e),YZX(c),YZX(v),p,true);
            p={p.z,p.x,p.y};
        }
    } else if (c.y>e.y) {
        if (c.z>e.z) {
            code=Edge(SwapXY(e),SwapXY(c),SwapXY(v),p,true);
            p=SwapXY(p);
        } else {
            code=Face(SwapYZ(e),SwapYZ(c),SwapYZ(v),p,true);
            p=SwapYZ(p);
        }
    } else if (c.z>e.z) code=Face(e,c,v,p,true);
    else {
        mTime=0;
        mPoint=mSphere.center;
        mType=Other;
        return true;
    }

    // 0xd9693f branches to failure on a NONZERO region code. Keep that
    // test even for computed contacts. The zero-code path originally
    // consumed unwritten stack coordinates. Use zero local coordinates.
    if (code!=0 || maxTime<mTime) {
        mType=Empty;
        return false;
    }
    mType=Point;
    mPoint=mBox.center;
    for (int i=0;i<3;++i) mPoint=mBox.axis[i]*(sign[i]*p[i])+mPoint;
    return true;
}

float IntrBox3Sphere3::VertexTime(Vec d,Vec v,float r2) {
    return Root(float(LengthSquared(d)-r2),float(DotXYZ(d,v)),float(LengthSquared(v)));
}
float IntrBox3Sphere3::EdgeTime(Point2 d,Point2 v,float speedSq,float r2) {
    return Root(float(Sq(d.x)+Sq(d.y)-r2),float(double(v.x)*d.x+double(v.y)*d.y),speedSq);
}

int IntrBox3Sphere3::Face(Vec e,Vec c,Vec v,Vec& point,bool initial) {
    const float r=mSphere.radius;
    if (initial && c.z<=double(e.z)+r) {
        mTime=0;
        return -1;
    }
    if (v.z>=0) return 0;

    const float r2=r*r;
    const float xz=float(Sq(v.x)+Sq(v.z)),yz=float(Sq(v.y)+Sq(v.z));
    const float sx=v.x<0 ? -1.f : 1.f,sy=v.y<0 ? -1.f : 1.f;
    const Vec d{c.x-sx*e.x,c.y-sy*e.y,c.z-e.z};
    const float x=sx*float(double(v.x)*d.z-double(v.z)*d.x);
    const float y=sy*float(double(v.y)*d.z-double(v.z)*d.y);
    const bool outsideX=x>r*v.x*sx,outsideY=y>r*v.y*sy;

    if ((outsideX && Sq(x)>double(r2)*xz) || (outsideY && Sq(y)>double(r2)*yz)) return 0;
    if (outsideX && outsideY) {
        if (LengthSquared(Cross(d,v))>LengthSquared(v)*r2) return 0;
        mTime=VertexTime(d,v,r2);
        point={sx*e.x,sy*e.y,e.z};
    } else if (outsideX) {
        mTime=EdgeTime({d.x,d.z},{v.x,v.z},xz,r2);
        point={sx*e.x,At(c.y,mTime,v.y),e.z};
    } else if (outsideY) {
        mTime=EdgeTime({d.y,d.z},{v.y,v.z},yz,r2);
        point={At(c.x,mTime,v.x),sy*e.y,e.z};
    } else {
        mTime=float((double(r)-d.z)/v.z);
        point={At(c.x,mTime,v.x),At(c.y,mTime,v.y),e.z};
    }
    return 1;
}

int IntrBox3Sphere3::JustEdge(float y,Vec e,Point2 d,Vec v,Vec& point) {
    const float r=mSphere.radius,r2=r*r;
    const float sy=v.y<0 ? -1.f : 1.f,dy=y-sy*e.y;
    const float x=sy*float(double(d.x)*v.y-double(dy)*v.x);
    const float z=sy*float(double(d.y)*v.y-double(dy)*v.z);
    if (x<0 || z<0 || Sq(x)+Sq(z)<=Sq(v.y)*r*r) {
        mTime=EdgeTime(d,{v.x,v.z},float(Sq(v.x)+Sq(v.z)),r2);
        point={e.x,At(y,mTime,v.y),e.z};
    } else {
        const Vec delta{d.x,dy,d.y};
        if (LengthSquared(Cross(delta,v))>LengthSquared(v)*r2) return 0;
        mTime=VertexTime(delta,v,r2);
        point={e.x,sy*e.y,e.z};
    }
    return 1;
}

int IntrBox3Sphere3::Edge(Vec e,Vec c,Vec v,Vec& point,bool initial) {
    const float r=mSphere.radius,dx=c.x-e.x,dz=c.z-e.z;
    if (initial && float(Sq(dx)+Sq(dz)-r*r)<=0) {
        mTime=0;
        return -1;
    }
    if (float(double(v.x)*dx+double(v.z)*dz)>=0) return 0;

    const float cross=float(double(v.z)*dx-double(v.x)*dz);
    if (cross<0) {
        if (v.z>=0) return 0;
        if (cross>=r*v.z) return JustEdge(c.y,e,{dx,dz},v,point);
        const int result=Face(SwapXZ(e),SwapXZ(c),SwapXZ(v),point,false);
        if (result==1) point=SwapXZ(point);
        return result;
    }
    if (v.x>=0) return 0;
    if (cross> -r*v.x) return Face(e,c,v,point,false);
    const int result=JustEdge(c.y,SwapXZ(e),{dz,dx},SwapXZ(v),point);
    if (result==1) point=SwapXZ(point);
    return result;
}

int IntrBox3Sphere3::Vertex(Vec e,Vec c,Vec v,Vec& point) {
    const Vec d=c-e;
    const float r2=mSphere.radius*mSphere.radius;
    if (float(LengthSquared(d)-r2)<=0) {
        mTime=0;
        return -1;
    }
    if (DotXYZ(v,d)>=0) return 0;
    const float yz=float(double(v.y)*d.z-double(v.z)*d.y);
    const float xz=float(double(v.x)*d.z-double(v.z)*d.x);
    const float yx=float(double(v.y)*d.x-double(v.x)*d.y);
    const float yz2=yz*yz,xz2=xz*xz,yx2=yx*yx;
    if ((xz<0 && yx>=0 && double(xz2)+yx2<=double(r2)*(v.x*v.x)) ||
        (yx<0 && yz<0 && double(yz2)+yx2<=double(r2)*(v.y*v.y)) ||
        (xz>=0 && yz>=0 && double(yz2)+xz2<=double(r2)*(v.z*v.z))) {
        mTime=VertexTime(d,v,r2);
        point={At(c.x,mTime,v.x),At(c.y,mTime,v.y),At(c.z,mTime,v.z)};
        return 1;
    }
    if (xz<0 && yx>=0) {
        const int result=Edge(SwapXY(e),SwapXY(c),SwapXY(v),point,false);
        if (result==1) point=SwapXY(point);
        return result;
    }
    if (yx<0 && yz<0) return Edge(e,c,v,point,false);
    const int result=Edge(SwapYZ(e),SwapYZ(c),SwapYZ(v),point,false);
    if (result==1) point=SwapYZ(point);
    return result;
}

} // namespace Moho::draw
