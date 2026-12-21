#pragma once
#include "decalinfo_fixture.h"
#include "../src/moho/DecalBuffer.h"
#include "../src/moho/DecalInfoArchive.h"

namespace decalinfo {
using namespace Moho;
inline gpg::Vector3 Vector(decal::F point) { return {point[0],point[1],point[2]}; }
inline SDecalInfo Make(Data d,U j) {
    SDecalInfo info;
    auto v=d.Value(j);
    info.mPosition=Vector(v.pos);
    info.mSize=Vector(v.size);
    info.mRotation=Vector(v.rotation);
    info.mTextures={v.texture,v.secondary};
    info.mLimitedVisibility=v.limited;
    info.mLodParam=v.lod;
    info.mExpires=v.expiry;
    info.mType=v.type;
    info.mId=d.Id(j);
    info.mArmy=v.owner;
    info.mSortOrder=v.order;
    return info;
}
inline void Verify(const SDecalInfo& info,Data d,U j) {
    auto v=d.Value(j);
    auto point=[](gpg::Vector3 p,decal::F a) {
        Check(p.x==a[0] && p.y==a[1] && p.z==a[2]);
    };
    point(info.mPosition,v.pos);
    point(info.mSize,v.size);
    point(info.mRotation,v.rotation);
    Check(info.mTextures[0]==v.texture && info.mTextures[1]==v.secondary && info.mType==v.type);
    Check(info.mLodParam==v.lod && info.mLimitedVisibility==v.limited && info.mExpires==v.expiry);
    Check(info.mId==d.Id(j) && info.mArmy==v.owner);
}
} // namespace decalinfo
