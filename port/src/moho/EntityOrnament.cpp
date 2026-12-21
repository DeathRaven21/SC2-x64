#include "EntityOrnament.h"
#include "Entity.h"
#include "MatrixOps.h"
#include <algorithm>
#include <atomic>
#include <cmath>

namespace Moho {
namespace {
std::atomic<unsigned> nextId{0};                                              // 0x18f8f90

void Dirty(Entity& entity) {
    if (entity.mDirty.Empty() && entity.mSim) entity.mDirty.MoveToTailOf(&entity.mSim->mDirty);
}

auto Find(Entity& entity,unsigned id) {
    auto& v=entity.mVariable.mOrnaments;
    return std::find_if(v.begin(),v.end(),[id](const auto& item) { return item.mId==id; });
}

template<class F> bool Change(Entity& entity,unsigned id,F&& action) {
    auto it=Find(entity,id);
    bool present=it!=entity.mVariable.mOrnaments.end();
    if (present) action(*it);
    // Matching the original, even a stale handle schedules an STI refresh.
    Dirty(entity);
    return present;
}

gpg::Matrix3 Product(const gpg::Matrix3& a,const gpg::Matrix3& b) {             // 0x780670
    gpg::Matrix3 result{};
    for (int i=0;i<3;++i)
        for (int j=0;j<3;++j)
            for (int k=0;k<3;++k) result.row[i][j]+=a.row[i][k]*b.row[k][j];
    return result;
}
} // namespace

unsigned AddOrnament(Entity& entity,RMeshBlueprint* mesh,int bone,float scale,float extra,bool flag) {
    if (!mesh) return ~0u;
    unsigned id=++nextId;
    auto& ornament=entity.mVariable.mOrnaments.emplace_back();
    ornament.mMesh=mesh;
    ornament.mId=id;
    ornament.mBone=unsigned(bone);
    ornament.mScale=scale;
    ornament.mUnknown2C=extra;
    ornament.mUnknown31=flag;
    Dirty(entity);
    return id;
}

bool RemoveOrnament(Entity& entity,unsigned id) {
    auto it=Find(entity,id);
    auto& v=entity.mVariable.mOrnaments;
    bool present=it!=v.end();
    if (present) v.erase(it);
    Dirty(entity);
    return present;
}

bool OffsetOrnament(Entity& entity,unsigned id,const gpg::Vector3& offset) {
    return Change(entity,id,[&](auto& o) { o.mTransform.position=offset+o.mTransform.position; });
}

bool RotateOrnament(Entity& entity,unsigned id,const Quaternionf& r) {
    return Change(entity,id,[&](auto& o) {
        auto q=o.mTransform.rotation;
        // 0x75f5b1 groups the three positive products in a different order
        // for each component. Retain the intermediate single-precision sums.
        o.mTransform.rotation={
            q.w*r.w-r.x*q.x-r.y*q.y-r.z*q.z,
            r.x*q.w+q.x*r.w+r.z*q.y-q.z*r.y,
            q.y*r.w+q.z*r.x+r.y*q.w-r.z*q.x,
            r.y*q.x+r.z*q.w+q.z*r.w-r.x*q.y};
    });
}

bool TransformOrnament(Entity& entity,unsigned id,const VTransform& delta) {
    return Change(entity,id,[&](auto& o) { o.mTransform=VTransform::Load(draw::Compose(o.mTransform,delta)); });
}

bool ShowOrnament(Entity& entity,unsigned id,bool enabled) {
    return Change(entity,id,[&](auto& o) { o.mUnknown30=enabled; });
}

void SetOrnamentValue(Entity& entity,unsigned id,float value) {
    Change(entity,id,[&](auto& o) { o.mUnknown2C=value; });
}

gpg::Matrix3 OrnamentAxes(float yaw,float pitch,float roll) {
    float cy=float(std::cos(double(yaw))),sy=float(std::sin(double(yaw)));
    float cp=float(std::cos(double(pitch))),sp=float(std::sin(double(pitch)));
    float cr=float(std::cos(double(roll))),sr=float(std::sin(double(roll)));
    gpg::Matrix3 y{{{cy,0,sy},{0,1,0},{-sy,0,cy}}};
    gpg::Matrix3 p{{{1,0,0},{0,cp,-sp},{0,sp,cp}}};
    gpg::Matrix3 r{{{cr,-sr,0},{sr,cr,0},{0,0,1}}};
    return Product(y,Product(p,r));
}
} // namespace Moho
