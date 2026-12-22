#include "ProjectileTrails.h"
#include "Camera.h"
#include "EntityBlueprint.h"
#include "MeshBlueprint.h"
#include "PrimitiveBatch.h"
#include "UserFrame.h"
#include <cmath>
#include <stdexcept>

namespace Moho::draw {

void BeginProjectileIndicators(ProjectileIndicatorTarget& target,const Camera& camera) {
    auto& batch=target.Queue();
    const float w=float(int(camera.size.x)),h=float(int(camera.size.y));
    batch.SetProjection({{{2/w,0,0,0},{0,2/-h,0,0},{0,0,-.5f,0},
                          {-1-1/w,1+1/h,.5f,1}}});
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});
    target.Select("TAlphaBlendLinearSampleNoDepth");
}

void ProjectileTrails::Update(unsigned id,gpg::Vector3 p,bool visible,int interval) {
    auto at=tracks.lower_bound(id);
    if (at==tracks.end() || at->first!=id) {                                  // 0xa65320, 0xa64e30
        if (tracks.size()>=0x14f38e) throw std::length_error("map/set<T> too long");
        auto& first=tracks.try_emplace(at,id)->second;
        first.samples.InsertRange(first.samples.end(),&p,&p+1);
        first.current=p;
        return;
    }
    auto& trail=at->second;
    trail.active=true;
    trail.current=p;
    trail.visible=visible;
    if (trail.counter<interval) ++trail.counter;
    else {
        trail.samples.InsertRange(trail.samples.end(),&p,&p+1);
        trail.counter=0;
    }
}

Point2 ProjectilePosition(const Camera& camera,gpg::Vector3 position) {
    const auto size=camera.size;
    const auto p=ProjectPoint(camera.matrices.viewProjection,position);
    // The marker and the first endpoint run through x87. Only the vertical
    // coordinate is rounded to a float before floor.
    return {float(std::floor((static_cast<long double>(p.x)+1)*size.x*.5L)),
            std::floor(float((static_cast<long double>(p.y)+1)*-size.y*.5L+size.y))};
}

namespace {
void Segment(PrimitiveBatch& batch,const Camera& camera,gpg::Vector3 a,gpg::Vector3 b,
             float width) {
    const auto size=camera.size;
    const auto [x0,y0]=ProjectilePosition(camera,a);
    const auto q=camera.Project(b,{0,size.y,size.x,0});
    const float x1=std::floor(q.x),y1=std::floor(q.y);
    batch.DrawQuad({{x0-width,y0,0},~0u,{0,0}},{{x0+width,y0,0},~0u,{1,0}},
                   {{x1+width,y1,0},~0u,{1,1}},{{x1-width,y1,0},~0u,{0,1}});
}
} // namespace

unsigned ProjectileTrails::Draw(ProjectileIndicatorTarget& target,UserFrameReceiver& frame,
                                const Camera& camera,float fraction,
                                const ProjectileIndicatorSettings& settings) {
    if (!settings.trails) return 0;
    BeginProjectileIndicators(target,camera);
    gpg::fastvector_n<void*,1024> entities;
    frame.Scene().Query(0x400,entities);
    for (auto* item:entities) {
        auto* entity=static_cast<UserEntity*>(item);
        if ((entity->mId.value>>28)!=1 || !entity->mBlueprint) continue;
        const auto& path=entity->mBlueprint->mStrategicIconName.mName;
        if (path.empty()) continue;
        auto texture=target.File(path.c_str());
        if (!texture) continue;
        auto record=frame.Entries().find(entity->mId.value);
        if (record==frame.Entries().end() || !record->second.data.mMesh) continue;
        const auto p=frame.Interpolate(*entity,fraction).position;
        const auto& scale=camera.scaled;
        const float span=(p.x*scale.x+p.y*scale.y)+p.z*scale.z+scale.w;
        Update(entity->mId.value,p,!(record->second.data.mMesh->mIconFadeInZoom>span),
               settings.sampleInterval);
    }

    auto& batch=target.Queue();
    batch.Flush();
    target.Select("TAlphaBlendLinearSampleNoDepth");
    target.Bind(target.Solid(unsigned(settings.trailColor)));
    unsigned drawn=0;
    gpg::fastvector_n<unsigned,16> expired;
    for (auto& [id,trail]:tracks) {
        if (!trail.active) {
            expired.InsertRange(expired.end(),&id,&id+1);
            continue;
        }
        if (trail.visible) {
            auto n=trail.samples.size();
            for (std::size_t j=1;j<n;++j) {
                // The last segment tracks the interpolated projectile tip.
                auto end=j+1==n ? trail.current:trail.samples[j];
                Segment(batch,camera,trail.samples[j-1],end,settings.halfWidth);
                ++drawn;
            }
        }
        trail.active=false;
    }
    for (auto id:expired) tracks.erase(id);
    batch.Flush();
    return drawn;
}
} // namespace Moho::draw
