#include "GeometreeCollision.h"
#include "../gpg/TriangleIntersection.h"
#include <algorithm>
#include <cfloat>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace Moho::draw {
using gpg::Vector3;
using gpg::Triangle;
using gpg::AxisAlignedBox;

double TriangleArea(float a,float b,float c) {
    double half=(double(a)+b+c)*.5;
    return std::sqrt((half-a)*(half-b)*(half-c)*half);
}

namespace {

bool OverlapAxes(const Vector3 (&point)[3],Vector3 extent) {
    // The nine separating axes from triangle edges crossed with box axes.
    // X and Y radii are accumulated on x87. Z reuses the saved floats.
    for (int i=0;i<3;++i) {
        int j=(i+1)%3,k=(i+2)%3;
        for (int edge=0;edge<3;++edge) {
            auto a=point[edge],b=point[(edge+1)%3],c=point[(edge+2)%3];
            auto delta=b-a;
            float u=b[j]*a[k]-b[k]*a[j];
            float v=c[k]*delta[j]-c[j]*delta[k];
            if (u>v) std::swap(u,v);
            float p=std::fabs(delta[j]),q=std::fabs(delta[k]);
            float radius=i==2 ? p*extent[k]+q*extent[j]
                              : float(double(p)*extent[k]+double(q)*extent[j]);
            if (std::max(u,-v)>radius+1.e-6f) return false;
        }
    }
    for (int i=0;i<3;++i) {
        float a=point[0][i],b=point[1][i],c=point[2][i];
        if (std::max({a,b,c})<-extent[i] || std::min({a,b,c})>extent[i]) return false;
    }
    return true;
}

Vector3 ApproximateNormal(const Triangle& tri) {
    auto n=Cross(tri.b-tri.a,tri.c-tri.a);
    float length=n.y*n.y+n.z*n.z+n.x*n.x;
    std::int32_t bits;
    std::memcpy(&bits,&length,sizeof bits);
    bits=(bits>>1)+0x1fc00000;
    std::memcpy(&length,&bits,sizeof length);
    return n*(1.f/length);
}
} // namespace

bool Intersects(const AxisAlignedBox& box,const Triangle& tri,Vector3 normal) {
    auto center=(box.high+box.low)*.5f;
    auto extent=(box.high-box.low)*.5f;
    Vector3 point[]{tri.a-center,tri.b-center,tri.c-center};
    if (!OverlapAxes(point,extent)) return false;
    double distance=std::fabs(Dot(point[0],normal));
    double radius=std::fabs(double(normal.z))*extent.z+std::fabs(double(normal.x))*extent.x
                  +std::fabs(double(normal.y))*extent.y;
    return distance<=radius;
}

bool Intersects(const Box3f& box,const Triangle& tri,Vector3 normal) {
    const auto& axis=box.axis;
    auto local=[&](Vector3 p) {
        Vector3 d=p-box.center;
        return Vector3{axis[0].DotReverse(d),axis[1].DotReverse(d),axis[2].DotReverse(d)};
    };
    Vector3 point[]{local(tri.a),local(tri.b),local(tri.c)};
    if (!OverlapAxes(point,box.extent)) return false;
    // The transformed normal uses X,Z,Y accumulation for axes 1 and 2.
    using gpg::collision::Xzy;
    Vector3 n{axis[0].DotReverse(normal),Xzy(normal,axis[1]),Xzy(normal,axis[2])};
    float distance=std::fabs(n.DotReverse(point[0]));
    float radius=std::fabs(n.z)*box.extent.z;
    radius=float(std::fabs(double(n.y))*box.extent.y+radius);
    return distance<=std::fabs(double(n.x))*box.extent.x+radius;
}

bool Overlaps(const AxisAlignedBox& bounds,const Box3f& box) {
    Vector3 extent=(bounds.high-bounds.low)*.5f;
    Vector3 d=box.center-(bounds.high+bounds.low)*.5f;
    const auto& axis=box.axis;
    Vector3 size=box.extent;
    // Expand each absolute rotation coefficient before testing the three
    // world axes, three local axes and nine cross products.
    Vector3 absAxis[3];
    for (int i=0;i<3;++i) {
        for (int j=0;j<3;++j) absAxis[j][i]=std::fabs(axis[j][i])+1.e-6f;
        double radius=double(size.x)*absAxis[0][i]+double(size.y)*absAxis[1][i]
                      +double(size.z)*absAxis[2][i]+extent[i];
        if (std::fabs(d[i])>radius) return false;
    }
    for (int j=0;j<3;++j)
        if (std::fabs(axis[j].DotReverse(d))>Dot(extent,absAxis[j])+size[j]) return false;

    for (int i=0;i<3;++i) {
        int u=i==1 ? 2 : 1;
        int v=i==0 ? 2 : 0;
        for (int j=0;j<3;++j) {
            int p=j==0 ? 1 : 0;
            int q=j==2 ? 1 : 2;
            float distance=std::fabs(axis[j][u]*d[v]-axis[j][v]*d[u]);
            double radius=double(size[p])*absAxis[q][i]+double(size[q])*absAxis[p][i]
                          +double(extent[u])*absAxis[j][v]+double(extent[v])*absAxis[j][u];
            if (distance>radius) return false;
        }
    }
    return true;
}

bool IntersectLine(const AxisAlignedBox& box,Vector3 origin,Vector3 inverseDirection,float& t) {
    t=-FLT_MAX;
    float last=FLT_MAX;
    for (int i=0;i<3;++i) {
        float inverse=inverseDirection[i];
        // The original threshold applies to the reciprocal.
        if (std::fabs(inverse)<1.e-6f) {
            if (origin[i]<box.low[i] || origin[i]>box.high[i]) return false;
        } else {
            float a=(box.low[i]-origin[i])*inverse;
            float b=(box.high[i]-origin[i])*inverse;
            if (a>b) std::swap(a,b);
            if (t<a) t=a;
            if (!(b>last)) last=b;
            if (t>last) return false;
        }
    }
    return true;
}

bool IntersectLine(const Triangle& tri,Vector3 origin,Vector3 direction,float& t) {
    return gpg::collision::IntersectTriangle<false,true>(tri,origin,direction,t);
}

Vector3 MeshPosition(const Geometree::Mesh& mesh,Geometree::Index vertex) {
    size_t i=size_t(mesh.baseVertex)+vertex;
    if (!mesh.vertices || i>=mesh.vertexCount || mesh.stride<sizeof(Vector3) ||
        i>(std::numeric_limits<size_t>::max()-sizeof(Vector3))/mesh.stride)
        throw std::out_of_range("Geometree vertex");
    Vector3 p;
    std::memcpy(&p,static_cast<const std::uint8_t*>(mesh.vertices)+i*mesh.stride,sizeof p);
    return p;
}

bool IntersectLine(const Geometree& tree,Vector3 origin,Vector3 direction,float& t) {
    t=FLT_MAX;
    if (!tree.root) return false;
    Vector3 inverse{1.f/direction.x,1.f/direction.y,1.f/direction.z};
    using Node=Geometree::Node;
    gpg::fastvector_n<const Node*,50> stack;
    auto push=[&](const Node* n) {
        if (!n) return;
        if (stack.mEnd==stack.mCapacity) stack.InsertRange(stack.mEnd,&n,&n+1);
        else *stack.mEnd++=n;
    };
    push(tree.root.get());
    const auto& mesh=tree.mesh;
    while (!stack.empty()) {
        const auto& n=**--stack.mEnd;
        float distance;
        if (!IntersectLine(n.box,origin,inverse,distance) || !(distance<t)) continue;
        if (!n.collisionLeaf) {
            push(n.right.get());
            push(n.left.get());
        } else if (!mesh.vertices) t=distance;
        else {
            auto point=[&](unsigned i) { return MeshPosition(mesh,mesh.GetIndex(n.firstIndex+i)); };
            for (unsigned j=0;j<n.triangles;++j) {
                Triangle tri{point(j*3),point(j*3+1),point(j*3+2)};
                if (IntersectLine(tri,origin,direction,distance) && distance<t) t=distance;
            }
        }
    }
    return t!=FLT_MAX;
}

void CollectTriangles(const Geometree& tree,const Box3f& box,std::vector<Geometree::Index>& indices,
                      Geometree::Index& minVertex,Geometree::Index& maxVertex) {
    if (!tree.root) return;
    const auto& mesh=tree.mesh;
    std::vector<const Geometree::Node*> stack{tree.root.get()};
    while (!stack.empty()) {
        auto& n=*stack.back();
        stack.pop_back();
        if (!Overlaps(n.box,box)) continue;
        if (!n.collisionLeaf) {
            if (n.right) stack.push_back(n.right.get());
            if (n.left) stack.push_back(n.left.get());
            continue;
        }
        for (unsigned j=0;j<n.triangles;++j) {
            auto first=n.firstIndex+3*j;
            auto a=mesh.GetIndex(first),b=mesh.GetIndex(first+1),c=mesh.GetIndex(first+2);
            if (mesh.vertices) {
                Triangle tri{MeshPosition(mesh,a),MeshPosition(mesh,b),MeshPosition(mesh,c)};
                if (!Intersects(box,tri,ApproximateNormal(tri))) continue;
            }
            indices.push_back(a+mesh.baseVertex);
            indices.push_back(b+mesh.baseVertex);
            indices.push_back(c+mesh.baseVertex);
        }
        // The entire leaf contributes bounds, even if no triangle survived.
        minVertex=std::min(minVertex,n.minVertex+mesh.baseVertex);
        maxVertex=std::max(maxVertex,n.maxVertex+mesh.baseVertex);
    }
}

} // namespace Moho::draw
