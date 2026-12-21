#include "Camera.h"
#include "../gpg/FloatMath.h"
#include "gpg/MatrixInverse.h"
#include "gpg/MatrixMultiply.h"

namespace Moho::draw {
namespace {
using gpg::Vector3;
using gpg::Vector4;
using gpg::Matrix4;

constexpr Matrix4 identity{{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
constexpr Vector4 clip[6]{
    {-1,0,0,-1},{1,0,0,-1},{0,-1,0,-1},{0,1,0,-1},{0,0,-1,0},{0,0,1,-1}
};

Vector4 Scale(Vector4 v,float factor) {
    return {v.x*factor,v.y*factor,v.z*factor,v.w*factor};
}

enum class Space { Local,World,Selection };

// Multiply the matrix by a column of plane coefficients. The three paths
// in 0x48da50 and 0x48e830 keep different sums live in SSE registers.
gpg::Plane ClipPlane(const Matrix4& m,Vector4 p,Space space) {
    Vector4 v;
    for (int i=0;i<4;++i) {
        auto& r=m.row[i];
        const float x=r[0]*p.x,y=r[1]*p.y,z=r[2]*p.z,w=r[3]*p.w;
        if (space==Space::Local) v[i]=(i==0 || i==3) ? w+z+x+y : x+y+w+z;
        else if (space==Space::World) {
            if (i<2) v[i]=z+x+w+y;
            else v[i]=i==2 ? w+y+x+z : z+w+y+x;
        } else v[i]=i==1 ? y+w+z+x : x+y+w+z;
    }
    float square=space==Space::Selection ? v.x*v.x+v.y*v.y+v.z*v.z : v.z*v.z+v.y*v.y+v.x*v.x;
    float factor=float(1./Sqrt(square));
    // ADDSS and MULSS preserve the destination NaN if both operands are
    // NaNs. Those signs affect frustum masks for zero FOV or aspect ratio.
    if (std::isnan(factor)) {
        bool selection=space==Space::Selection;
        float first=selection ? v.x : v.z,last=selection ? v.z : v.x;
        factor=std::isnan(first) ? first : std::isnan(v.y) ? v.y : last;
        if (selection) return {{factor,factor,factor},-factor};
        auto scale=[&](float c) { return std::isnan(c) ? c : factor; };
        return {{factor,scale(v.y),scale(v.z)},-scale(v.w)};
    }
    const volatile float distance=v.w*factor;
    return {{factor*v.x,v.y*factor,v.z*factor},-distance};
}

double Span(Vector3 delta) {
    return Sqrt(delta.x*delta.x+delta.z*delta.z+delta.y*delta.y);
}

long double HalfTangent(float angle) {
    // Keep both FPTAN results live through the aspect comparison. Outside
    // its supported range FPTAN would leave a different x87 stack depth.
    long double half=angle*.5L,result;
    if (!(std::fabs(half)<0x1p63L)) return std::tan(half);
    __asm__ volatile("fldt %1\n\tfptan\n\tfstp %%st(0)\n\tfstpt %0"
                     : "=m"(result) : "m"(half) : "st","st(1)");
    return result;
}

} // namespace

Matrix4 RigidInverse(const Matrix4& m) {
    Matrix4 inverse{};
    const auto& t=m.row[3];
    for (int i=0;i<3;++i) {
        for (int j=0;j<3;++j) inverse.row[i][j]=m.row[j][i];
        auto& axis=m.row[i];
        inverse.row[3][i]=-(t[2]*axis[2]+t[1]*axis[1]+t[0]*axis[0]);
    }
    inverse.row[3][3]=1;
    return inverse;
}

Matrix4 LookAtMatrix(Vector3 eye,Vector3 target,Vector3 up) {
    Vector3 back=eye-target;
    if (Normalize(back)==0) back={0,0,1};
    Vector3 right=Cross(up,back);
    if (Normalize(right)==0) {
        // The original constructs a second candidate if up and back align.
        auto [x,y,z]=back;
        right=Unit({z*z-(-x*y),-x*x-y*z,y*y-z*x});
    }
    Vector3 vertical=Cross(back,right);
    return {{{right.x,right.y,right.z,0},{vertical.x,vertical.y,vertical.z,0},
             {back.x,back.y,back.z,0},{eye.x,eye.y,eye.z,1}}};
}

Matrix4 LookAtView(Vector3 eye,Vector3 target,Vector3 up) {
    return RigidInverse(LookAtMatrix(eye,target,up));
}

Rotation RotationFromMatrix(const gpg::Matrix3& matrix) {
    const auto& m=matrix.row;
    const float trace=m[0].x+m[1].y+m[2].z;
    if (trace>0) {
        double root=Sqrt(trace+1.f);
        float k=.5f/float(root);
        return {float(root*.5),(m[2].y-m[1].z)*k,(m[0].z-m[2].x)*k,(m[1].x-m[0].y)*k};
    }
    int i=m[1].y>m[0].x ? 1 : 0;
    if (m[2].z>m[i][i]) i=2;
    const int j=(i+1)%3,k=(j+1)%3;
    double root=Sqrt(m[i][i]-m[j][j]-m[k][k]+1.f);
    float factor=.5f/float(root);
    Vector3 axis;
    axis[i]=float(root*.5);
    axis[j]=(m[i][j]+m[j][i])*factor;
    axis[k]=(m[i][k]+m[k][i])*factor;
    return {(m[k][j]-m[j][k])*factor,axis.x,axis.y,axis.z};
}

Rotation RotationFromAxes(const gpg::Matrix3& axes) {
    gpg::Matrix3 m;
    for (int i=0;i<3;++i)
        for (int j=0;j<3;++j)
            m.row[i][j]=gpg::LoadX87(axes.row[j][i]);
    return RotationFromMatrix(m);
}

Matrix4 Perspective(float horizontal,float vertical,float nearZ,float farZ,float aspect) {
    auto h=HalfTangent(horizontal),v=HalfTangent(vertical);
    float x=float(h),y=float(v);
    if (v*aspect>h) y=(1.f/aspect)*x;
    else x=aspect*y;
    float rx=1.f/(x-(-x)),ry=1.f/(y-(-y));
    const volatile float dx=(-x+x)*rx,dy=(-y+y)*ry; // XOR the signs after scaling.
    return {{{rx*2.f,0,0,0},{0,ry*2.f,0,0},
             {-dx,-dy,farZ/(nearZ-farZ),-1},
             {0,0,nearZ*farZ/(farZ-nearZ),0}}};
}

Camera::Camera() : Camera(Pose{{1,0,0,0},{}},identity) {
    SetLOD(defaultLOD);
}

Camera::Camera(const Pose& p,const Matrix4& projection) {
    local.planes.resize(6,{});
    world.planes.resize(6,{});
    Update(p,projection);
}

void Camera::Update(const Pose& p,const Matrix4& projection) {
    pose=Pose::Load(p);
    matrices.view=p.Inverse().ToMatrix();
    matrices.projection=projection;
    inverseView=p.ToMatrix();
    Matrix4 inverse;
    // D3DX leaves the output scratch matrix untouched on a singular inverse.
    inverseProjection=gpg::gal::InvertMatrix(projection.row,inverse.row) ? inverse : inverseView;
    matrices.viewProjection=gpg::gal::MultiplyMatrices(matrices.view,matrices.projection);
    inverseViewProjection=gpg::gal::MultiplyMatrices(inverseProjection,inverseView);
    for (int i=0;i<6;++i) {
        local.planes[i]=ClipPlane(matrices.projection,clip[i],Space::Local);
        world.planes[i]=ClipPlane(matrices.viewProjection,clip[i],Space::World);
    }
    local.Rebuild();
    world.Rebuild();

    auto left=ProjectPoint(inverseProjection,{-1,0,0});
    auto right=ProjectPoint(inverseProjection,{1,0,0});
    auto farLeft=ProjectPoint(inverseProjection,{-1,0,1});
    auto farRight=ProjectPoint(inverseProjection,{1,0,1});
    float nearSpan=float(Span(left-right));
    float slope=float((Span(farLeft-farRight)-nearSpan)/(double(farLeft.z)-left.z));
    float intercept=nearSpan-left.z*slope;
    for (int i=0;i<4;++i) {
        auto& row=matrices.view.row[i];
        width[i]=(row[1]+row[0])*0.f+row[3]*intercept+row[2]*slope;
    }
    // An update resets pixel width from the unscaled span. SetLOD and
    // SetViewport each use the LOD-adjusted span instead.
    pixel=Scale(width,1.f/size.x);
    scaled=Scale(width,lod);
}

void Camera::SetLOD(float factor) {
    lod=factor;
    scaled=Scale(width,lod);
    pixel=Scale(scaled,1.f/size.x);
}

Ray Camera::ScreenRay(Point2 p,gpg::Rect2f viewport) const {
    float x=(p.x-viewport.x0)/(viewport.x1-viewport.x0)*2.f-1.f;
    float y=(p.y-viewport.y0)/(viewport.y1-viewport.y0)*2.f-1.f;
    auto line=ProjectSegment(inverseViewProjection,{{x,y,0},{x,y,1}});
    return Ray::Between(line.a,line.b);
}

Point2 Camera::Project(Vector3 p,gpg::Rect2f viewport) const {
    auto v=ProjectPoint(matrices.viewProjection,p);
    return {(viewport.x1-viewport.x0)*(v.x-(-1.f))*.5f+viewport.x0,
            (viewport.y1-viewport.y0)*(v.y-(-1.f))*.5f+viewport.y0};
}

Frustum Camera::Selection(gpg::Rect2f rect) const {
    const float edges[]{(rect.x0-origin.x)/size.x*2.f-1.f,-((rect.x1-origin.x)/size.x*2.f-1.f),
                        -((rect.y1-origin.y)/size.y*2.f-1.f),(rect.y0-origin.y)/size.y*2.f-1.f,0,-1};
    Frustum result;
    result.planes.resize(6,{});
    for (int i=0;i<6;++i) {
        auto p=clip[i];
        p.w=edges[i];
        result.planes[i]=ClipPlane(matrices.viewProjection,p,Space::Selection);
    }
    result.Rebuild();
    return result;
}

void Camera::SetLookAt(Vector3 eye,Vector3 target,Vector3 up) {
    Matrix4 m=LookAtMatrix(eye,target,up);
    SetPose({RotationFromAxes(m.Upper3()),eye});
}

void Camera::SetOrthographic(int w,int h,float nearZ,float farZ) {
    float left=float(int(0u-unsigned(w)))*.5f,right=float(w)*.5f;
    float bottom=float(int(0u-unsigned(h)))*.5f,top=float(h)*.5f;
    float a=-nearZ,b=-farZ;
    SetProjection({{{2.f/(right-left),0,0,0},
                    {0,2.f/(top-bottom),0,0},
                    {0,0,1.f/(b-a),0},
                    {(left+right)/(left-right)-1.f/float(w),
                     (bottom+top)/(bottom-top)+1.f/float(h),a/(a-b),1}}});
}

void Camera::SetFPS(float aspect) {
    float fov=fpsFov*.01745329238474369f;
    SetProjection(Perspective(fov,fov,-1.f,-10000.f,aspect));
}

void Camera::SetViewport(Point2 pos,Point2 extent) {
    origin={gpg::LoadX87(pos.x),gpg::LoadX87(pos.y)};
    size={gpg::LoadX87(extent.x),gpg::LoadX87(extent.y)};
    pixel=Scale(scaled,1.f/size.x);
}

} // namespace Moho::draw
