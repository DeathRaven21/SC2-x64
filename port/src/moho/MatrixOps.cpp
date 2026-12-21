#include "MatrixOps.h"
#include "OrderedFloat.h"
#include "../gpg/FloatMath.h"
#include "gpg/MatrixInverse.h"
#include "gpg/MatrixMultiply.h"
#include "gpg/Str.h"
#include <cmath>
#include <xmmintrin.h>

namespace Moho::draw {

std::string Format(const gpg::Vector3& v) { return gpg::STR_Printf("x=%f,y=%f,z=%f",v.x,v.y,v.z); }
std::string Format(const gpg::Vector4& v) {
    return gpg::STR_Printf("x=%f,y=%f,z=%f,w=%f",v.x,v.y,v.z,v.w);
}
std::string Format(const Rotation& q) {
    return gpg::STR_Printf("v=(%s),s=%f",Format(gpg::Vector3{q.x,q.y,q.z}).c_str(),q.w);
}
std::string Format(const VEulers3& v) { return gpg::STR_Printf("r=%f,p=%f,y=%f",v.roll,v.pitch,v.yaw); }
std::string Format(const VAxes3& a) {
    return gpg::STR_Printf("X=(%s) Y=(%s) Z=(%s)",Format(a.row[0]).c_str(),
                           Format(a.row[1]).c_str(),Format(a.row[2]).c_str());
}
std::string Format(const Pose& pose) {
    return gpg::STR_Printf("t=%s, r={%s}",Format(pose.position).c_str(),Format(pose.rotation).c_str());
}

VMatrix4 Multiply(const VMatrix4& a,const VMatrix4& b) {
    return gpg::gal::MultiplyMatrices(a,b);
}

void MultiplyAffine(VMatrix4& out,const VMatrix4& a,const VMatrix4& b) {
    // The fourth column belongs to the caller. Both operands can alias out.
    const auto rhs=b;
    for (int row=0;row<4;++row) {
        const auto x=a.row[row][0],y=a.row[row][1],z=a.row[row][2];
        for (int col=0;col<3;++col) {
            float v=z*rhs.row[2][col]+y*rhs.row[1][col]+x*rhs.row[0][col];
            out.row[row][col]=row==3 ? v+rhs.row[3][col] : v;
        }
    }
}

bool Invert(VMatrix4& m) {
    VMatrix4 result;
    // The original wrappers blindly copied uninitialized scratch on failure.
    if (!gpg::gal::InvertMatrix(m.row,result.row)) return false;
    m=result;
    return true;
}

namespace {
long double Tan(long double angle) {
    if (!(std::fabs(angle)<0x1p63L)) return std::tan(angle);
    long double result;
    __asm__ volatile("fldt %1\n\tfptan\n\tfstp %%st(0)\n\tfstpt %0"
                     : "=m"(result) : "m"(angle) : "st","st(1)");
    return result;
}
constexpr float halfPi=1.5707963267948966f;
} // namespace

VMatrix4 RotationMatrix(gpg::Vector3 axis,float radians) {
    // The 32-bit D3DXVec3Normalize uses the same reciprocal square-root
    // refinement as D3DXPlaneFromPointNormal in ClipPlane9.h.
    const float n=axis.Dot(axis);
    if (n>=0x1p-46f) {
        const float r=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(n)));
        axis*=(3.f-(r*n)*r)*(.5f*r);
    } else axis={};
    const double x=axis.x,y=axis.y,z=axis.z;
    const float s=float(Sine(radians)),c=float(Cosine(radians)),k=1.f-c;
    // The diagonal is accumulated in x87. Off-diagonal pairs share one
    // already rounded product before the sine term is added or subtracted.
    const float xy=float(x*y*k),xz=float(x*z*k),yz=float(y*z*k);
    return {{{float(c+x*x*k),float(xy+s*z),float(xz-s*y),0},
             {float(xy-s*z),float(c+y*y*k),float(yz+s*x),0},
             {float(xz+s*y),float(yz-s*x),float(c+z*z*k),0},{0,0,0,1}}};
}

VMatrix4 RotationMatrix(const Rotation& rotation) {
    const auto [w,x,y,z]=rotation;
    const float xx=x*x,yy=y*y,zz=z*z;
    const float xy=x*y,xz=x*z,yz=y*z,wx=w*x,wy=w*y,wz=w*z;
    auto diag=[](float a,float b) { return float(1.-2.*(double(a)+b)); };
    return {{{diag(yy,zz),2.f*(xy+wz),2.f*(xz-wy),0},
             {2.f*(xy-wz),diag(xx,zz),2.f*(yz+wx),0},
             {2.f*(xz+wy),2.f*(yz-wx),diag(xx,yy),0},{0,0,0,1}}};
}

double Cotangent(float radians) { return double(-Tan(static_cast<long double>(radians)+halfPi)); }
double Tangent(float radians) { return double(Tan(radians)); }

VMatrix4 PerspectiveFov(float fov,float aspect,float nearZ,float farZ) {
    const auto y=-Tan(fov*.5L+halfPi);
    const float inv=1.f/(nearZ-farZ);
    return {{{float(y/aspect),0,0,0},{0,float(y),0,0},
             {0,0,inv*farZ,-1},{0,0,nearZ*farZ*inv,0}}};
}

VMatrix4 PerspectiveOffCenter(float left,float right,float bottom,float top,float nearZ,float farZ) {
    float x=1.f/(right-left),y=1.f/(top-bottom);
    return {{{x*2.f,0,0,0},{0,y*2.f,0,0},
             {-(right+left)*x,-(top+bottom)*y,farZ/(nearZ-farZ),-1},
             {0,0,nearZ*farZ/(farZ-nearZ),0}}};
}

VMatrix4 FromRows(Vector4f a,Vector4f b,Vector4f c,Vector4f d) {
    return {{{gpg::LoadX87(a.x),a.y,a.z,a.w},{b.x,b.y,b.z,b.w},
             {c.x,c.y,c.z,c.w},{d.x,d.y,d.z,d.w}}};
}

Vector4f Swizzle(Vector4f v,int x,int y,int z,int w) { return {v[x],v[y],v[z],v[w]}; }
float Lane(Vector4f v,int i) { return v[i]; }

bool Equal(const Pose& a,const Pose& b) {
    const auto& q=a.rotation;
    const auto& r=b.rotation;
    return q.w==r.w && q.x==r.x && q.y==r.y && q.z==r.z &&
           a.position.x==b.position.x && a.position.y==b.position.y && a.position.z==b.position.z;
}

namespace {
template<class F> Pose ComposePose(const Pose& parent,const Pose& child) {
    // The 0x521c90 SIMD product multiplies by sign masks, then adds
    // pairs. Using unary minus would flip the sign of a propagated NaN.
    const auto [w,x,y,z]=detail::Components<F>(parent.rotation);
    const auto [s,u,v,t]=detail::Components<F>(child.rotation);
    Rotation q{((t*z)*F(-1)+(y*v)*F(-1))+(w*s+F(-1)*(x*u)),
               ((v*z)*F(-1)+y*t)+(w*u+x*s),
               (u*z+y*s)+(w*v+F(-1)*(x*t)),
               (s*z+(y*u)*F(-1))+(w*t+x*v)};
    const F dx=x+x,dy=y+y,dz=z+z;
    const F xx=dx*x,yy=dy*y,zz=dz*z;
    const F xy=dy*x,xz=dz*x,yz=dz*y,wx=dx*w,wy=dy*w,wz=dz*w;
    const F a(child.position.x),b(child.position.y),c(child.position.z);
    return {q,{c*(wy+xz)+(b*(xy-wz)+a*(F(1)-yy-zz))+F(parent.position.x),
               c*(yz-wx)+(b*(F(1)-xx-zz)+a*(wz+xy))+F(parent.position.y),
               c*(F(1)-xx-yy)+(b*(wx+yz)+a*(xz-wy))+F(parent.position.z)}};
}
} // namespace

Pose Compose(const Pose& parent,const Pose& child) {
    Pose p=ComposePose<float>(parent,child);
    if (detail::HasNaN(p.rotation) || std::isnan(p.position.x) ||
        std::isnan(p.position.y) || std::isnan(p.position.z))
        return ComposePose<detail::OrderedFloat>(parent,child);
    return p;
}

} // namespace Moho::draw
