#include "AniSkel.h"
#include "ScmResource.h"
#include "Camera.h"
#include "MatrixOps.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {
void Merge(gpg::Sphere& a,const gpg::Sphere& b) {                              // 0x5ed390
    const auto delta=b.center-a.center;
    float d2=delta.z*delta.z+delta.y*delta.y+delta.x*delta.x;
    float r=b.radius-a.radius;
    if (r*r>=d2) {
        if (b.radius>=a.radius) a=b;
        return;
    }
    auto distance=draw::Sqrt(d2);
    const float radius=(float(distance)+a.radius+b.radius)*.5f;
    // On this branch the x86 code writes X and interpolated Z to the
    // first TWO components, leaving the third component untouched.
    float z=a.center.z;
    if (distance>.001f) {
        float t=(radius-a.radius)/float(distance);
        a.center.x=delta.x*t+a.center.x;
        z=delta.z*t+z;
    }
    a.center.y=z;
    a.radius=radius;
}
} // namespace

CAniSkel::CAniSkel() : mBones(1),mByName{0} {
    mBones[0].name="Root";
}

CAniSkel::CAniSkel(const RScmResource& mesh) {
    mWeightedBones=mesh.Header().weightedBones;
    auto names=mesh.BoneNames();
    mBones.resize(names.size());
    mByName.resize(names.size());
    for (unsigned i=0;i<names.size();++i) {
        const auto source=mesh.Bone(i);
        auto& bone=mBones[i];
        mByName[i]=int(i);
        bone.name=names[i];
        bone.parent=source.parent;
        bone.local=draw::Pose::Load(source.rotation,source.position);
        bone.inverse.rotation=draw::RotationFromAxes(source.inverse.Upper3());
        const auto& t=source.inverse.row[3];
        bone.inverse.position={t[0],t[1],t[2]};
        bone.bind=bone.parent==-1 ? bone.local :
            draw::Pose::Load(draw::Compose(mBones[bone.parent].bind,bone.local));
    }
    std::sort(mByName.begin(),mByName.end(),[this](int a,int b) {              // 0x5ec660
        int order=std::strcmp(mBones[a].name.c_str(),mBones[b].name.c_str());
        return order ? order<0 : a<b;
    });
    ComputeBounds(mesh);
}

void CAniSkel::ComputeBounds(const RScmResource& mesh) {
    for (unsigned i=0;i<mesh.Header().vertices;++i) {
        auto v=mesh.Vertex(i);
        auto& bone=mBones[v.bones[0]];
        auto p=bone.inverse.rotation.Rotate(v.position)+bone.inverse.position;
        auto& box=bone.bounds; // starts at the origin, unlike the mesh box
        for (int k=0;k<3;++k) {
            if (!(p[k]>box.low[k])) box.low[k]=p[k];
            if (p[k]>box.high[k]) box.high[k]=p[k];
        }
    }

    // 0x5ed4f0. Parents precede children in the file. Calculate subtrees
    // once, in reverse order, folding each parent's children in file order.
    std::vector<std::vector<unsigned>> children(mBones.size());
    for (unsigned i=0;i<mBones.size();++i)
        if (mBones[i].parent>=0) children[mBones[i].parent].push_back(i);
    for (size_t i=mBones.size();i-->0;) {
        auto& b=mBones[i];
        auto extent=b.bounds.high-b.bounds.low;
        b.sphere={b.bind.position,float(draw::Sqrt(extent.Dot(extent))*.5)};
        for (auto child:children[i]) Merge(b.sphere,mBones[child].sphere);
    }
    float root=mBones[0].sphere.radius;
    for (auto& b:mBones)
        b.relativeRadius=(b.parent==0 || b.sphere.radius<.001f) ? 1.f : b.sphere.radius/root;
}

int CAniSkel::FindBone(const char* name) const {
    if (!name) return -1;
    int first=0,last=int(mByName.size());
    while (first<last) {
        int mid=(first+last)/2,index=mByName[mid];
        int order=std::strcmp(name,mBones[index].name.c_str());
        if (order<0) last=mid;
        else if (order>0) first=mid+1;
        else return index;
    }
    return -1;
}

std::vector<int> CAniSkel::Children(int parent) const {
    std::vector<int> result;
    for (unsigned i=0;i<mBones.size();++i)
        if (mBones[i].parent==parent) result.push_back(int(i));
    return result;
}

CAniResourceSkel::CAniResourceSkel(const RScmResource& resource)
    : CAniSkel(resource),mName(resource.mName) {}

std::shared_ptr<CAniSkel> DefaultSkel() {
    static CAniDefaultSkel root;
    return std::shared_ptr<CAniSkel>(&root,+[](CAniSkel*) {});
}
} // namespace Moho
