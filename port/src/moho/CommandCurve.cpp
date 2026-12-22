#include "CommandCurve.h"
#include "DrawMath.h"
#include "PrimitiveBatch.h"
#include <algorithm>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
double Magnitude(Vec p) {
    return draw::Sqrt(p.x*p.x+p.z*p.z+p.y*p.y);
}
Vec Offset(Vec d,float scale) {
    return Vec{d.z-d.y*0.f,d.x*0.f-d.z*0.f,d.y*0.f-d.x}*scale;
}
} // namespace

void CommandCurve::Draw(PrimitiveBatch& batch,int segments,float width,std::uint32_t color,
                        float startU,float repeat) const {
    // The original increments a signed 32-bit count, then clamps to two samples.
    const int count=std::max(2,int(unsigned(segments)+1));
    const float step=1.f/float(count-1),inverseWidth=1.f/width;
    Vec previous{},lastSide{};
    float u=startU;
    for (int i=0;i<count;++i) {
        const float t=float(i)*step,s=t*t,c=s*t;
        const float a=(c*2.f-s*3.f)+t*0.f+1.f,b=(s*3.f-c*2.f)+t*0.f;
        const float ta=(c-s*2.f)+t,tb=(c-s)+t*0.f;
        const Vec p=from*a+to*b+depart*ta+arrive*tb;
        const float ds=t*2.f,dc=s*3.f;
        const Vec derivative=from*(dc*2.f-ds*3.f)+to*(ds*3.f-dc*2.f)
                            +depart*((dc-ds*2.f)+1.f)+arrive*(dc-ds);
        const double length=Magnitude(derivative);
        const Vec direction=length>1.e-6f?derivative*(1.f/float(length)):Vec{};
        const Vec side=Offset(direction,width*.5f);
        // The initial sample advances U by the distance from the world origin.
        const float next=float(Magnitude(p-previous)*inverseWidth*repeat+u);
        if (i) {
            batch.DrawQuad({previous+lastSide,color,{u,0}},{previous-lastSide,color,{u,1}},
                           {p-side,color,{next,1}},{p+side,color,{next,0}});
        }
        previous=p;
        lastSide=side;
        u=next;
    }
}
} // namespace Moho
