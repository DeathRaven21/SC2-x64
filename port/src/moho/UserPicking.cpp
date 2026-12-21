#include "UserPicking.h"
#include "Camera.h"
#include "StrategicSettings.h"
#include "ScmResource.h"
#include "UnitBlueprint.h"
#include "UserFrame.h"
#include "gpg/Str.h"
#include <cmath>
#include <limits>

namespace Moho {
bool draw::IntersectsLine(const Ray& line,const Box3f& box) {
    const auto delta=line.origin-box.center;
    const auto cross=Cross(line.direction,delta);
    gpg::Vector3 projected;
    for (int i=0;i<3;++i)
        projected[i]=std::fabs(float(Dot(line.direction,box.axis[i])));
    for (int i=0;i<3;++i) {
        const int j=(i+1)%3,k=(i+2)%3;
        // The products are added on the x87 stack before the float store.
        float radius=float(double(box.extent[j])*projected[k]+double(box.extent[k])*projected[j]);
        if (std::fabs(float(Dot(cross,box.axis[i])))>radius) return false;
    }
    return true;
}

bool UserFrameReceiver::ModelBounds(const UserUnit& unit,draw::Box3f& out,float fraction) {
    auto it=mRecords.find(unit.mId.value);
    if (it==mRecords.end() || it->second.object.get()!=&unit) return false;
    auto& r=it->second;
    if (!r.data.mScmResource) return false;
    out=r.pose.Model(r.data,fraction,&r.data.mScmResource->Bounds());
    return true;
}

std::vector<UserEntity*> UserFrameReceiver::Visible(const draw::Camera& camera) const {
    gpg::fastvector_n<void*,100> hits;
    mScene.Query(0x100,camera.world,hits);
    std::vector<UserEntity*> out;
    out.reserve(hits.size());
    for (auto* hit:hits) out.push_back(static_cast<UserEntity*>(hit));
    return out;
}

UserEntity* UserFrameReceiver::Pick(const draw::Camera& camera,draw::Point2 screen,float distance,
                                    float radius,float fraction) {
    auto frustum=camera.Selection({screen.x-radius,screen.y-radius,screen.x+radius,screen.y+radius});
    gpg::fastvector_n<void*,20> candidates;
    mScene.Query(distance>StrategicSettings::zoomLowerBound?0x100:0x300,frustum,candidates);
    auto line=camera.ScreenRay(screen);
    const auto* rules=mOrders.rules;
    const auto* area=mOrders.playable;
    auto* focus=mPlayer.Army(mOrders.view.army);
    auto parent=[&](const Record& r) -> UserEntity* {
        auto it=mRecords.find(r.data.mUnknown68.value);
        return it==mRecords.end()?nullptr:it->second.object.get();
    };
    Record* best=nullptr;
    float closest=std::numeric_limits<float>::max();
    bool bestUnit=false;
    for (auto* raw:candidates) {
        auto* e=static_cast<UserEntity*>(raw);
        auto* unit=dynamic_cast<UserUnit*>(e);
        if (e->mDead || (bestUnit && !unit)) continue;
        if (!e->HasCategory(rules,"SELECTABLE") && e->HasCategory(rules,"UNTARGETABLE") &&
            !e->HasCategory(rules,"FERRYBEACON")) continue;
        auto* record=FindRecord(*e);
        if (!record) continue;
        auto& r=*record;
        if (auto* owner=parent(r);owner && owner->HasCategory(rules,"CARRIER")) continue;
        if (unit && ((unit->mFlags698&0x20) || !unit->IsSelectable(rules))) continue;
        if (Owner(e->mId)!=focus) {
            const auto& p=e->mPosition;
            if (area && (int(p.x)<area->x0 || int(p.x)>=area->x1 ||
                         int(p.z)<area->y0 || int(p.z)>=area->y1)) continue;
            if (unit && unit->mUnitVariable.mFlags68[2]) continue;
        }
        if (r.data.mScmResource && e->mBlueprint) {
            auto box=r.pose.Selection(r.data,fraction,&r.data.mScmResource->Bounds(),e->mBlueprint);
            auto p=r.pose.Interpolate(r.data,fraction).position;
            const auto& v=camera.pixel;
            float pad=((p.x*v.x+p.z*v.z+p.y*v.y)+v.w)*radius;
            for (int i=0;i<3;++i) box.extent[i]+=pad;
            if (!draw::IntersectsLine(line,box)) continue;
        }
        auto delta=camera.Project(r.pose.Interpolate(r.data,fraction).position)-screen;
        float d=delta.x*delta.x+delta.y*delta.y;
        if (d<closest || (best && unit && !bestUnit)) {
            closest=d;
            best=&r;
            bestUnit=unit!=nullptr;
        }
    }
    if (!best) return nullptr;
    auto* hit=best->object.get();
    if (auto* attached=parent(*best)) {
        auto* transport=dynamic_cast<UserUnit*>(attached);
        if (transport && (transport->HasCategory(rules,"TRANSPORTATION") ||
            (transport->HasCategory(rules,"FACTORY") && !hit->HasCategory(rules,"SELECTABLE"))))
            return transport;
    } else if (auto* unit=dynamic_cast<UserUnit*>(hit);unit && unit->mBeingBuilt) {
        auto* source=dynamic_cast<UserUnit*>(unit->mBuilder.Get());
        auto* bp=hit->mBlueprint?hit->mBlueprint->AsUnit():nullptr;
        if (source && !source->mDead && source->mBlueprint && bp &&
            gpg::STR_ToLower(bp->mGeneral.mUpgradesFrom.mName.c_str())==
            gpg::STR_ToLower(source->mBlueprint->mBlueprintId.c_str()))
            return source;
    }
    return hit;
}
} // namespace Moho
