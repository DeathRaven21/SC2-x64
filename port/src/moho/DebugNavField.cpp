#include "DebugNavField.h"
#include "Camera.h"
#include "CommandPath.h"
#include "DrawCull.h"
#include "HeightMap.h"
#include "NavigationRouteState.h"
#include "PathSearch.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
using Color=draw::DebugDraw::Color;
struct Tiles {
    const DebugNavField& view;
    const PathGrid& costs;
    const NavigationRouteState* route=nullptr;
    float elevation=0;
    bool debugPaths=false;

    void Traverse() const {
        int level=0;
        int size=std::max(view.map.Width()-1,view.map.Height()-1);
        while (draw::GridStep(level)<size) ++level;
        Visit(0,0,level,(1u<<(view.camera.world.planes.size()&31))-1);
    }
    void Visit(int x,int z,int level,unsigned planes) const {
        int size=draw::GridStep(level);
        int endX=std::min(x+size,view.map.Width()-1),endZ=std::min(z+size,view.map.Height()-1);
        int lod=0;
        for (int n=size-1;n && lod<view.map.LevelCount();n>>=1) ++lod;
        auto range=view.map.Range(x>>lod,z>>lod,lod);
        gpg::AxisAlignedBox box{{float(x),range.low*(1.f/128),float(z)},
                                {float(endX),range.high*(1.f/128),float(endZ)}};
        if (!draw::Cull(view.camera.world,box,planes)) return;
        auto c=box.Center();
        auto s=view.camera.scaled;
        float distance=((s.z*c.z+s.y*c.y)+s.x*c.x)+s.w;
        if (route) distance=debugPaths ? 0.f:std::min(700.f,distance);
        float limit=level==1 ? 75.f:level==2 ? 500.f:std::numeric_limits<float>::infinity();
        if (level && distance<limit) {
            int step=draw::GridStep(level-1);
            for (int j=z;j<endZ;j+=step)
                for (int i=x;i<endX;i+=step)
                    Visit(i,j,level-1,planes);
            return;
        }
        if (!route) {
            auto h=view.map.View();
            for (int j=z;j<endZ;++j)
                for (int i=x;i<endX;++i) {
                    auto cost=costs.At({std::int16_t(i),std::int16_t(j)});
                    if (cost>=254)
                        view.out.AddQuad(h.Point(i+1,j),h.Point(i+1,j+1),h.Point(i,j+1),h.Point(i,j),
                                         cost==254 ? 0x30ff69b4:0x30ff0000);
                }
            return;
        }
        const auto& flow=*route->mPreviousDirections;
        if (!debugPaths && (endX<flow.origin.x || x>flow.origin.x+flow.width ||
                            endZ<flow.origin.z || z>flow.origin.z+flow.height)) return;
        int step=distance>=200.f ? std::min(5,int(distance)/100-1):0;
        int remaining=step;
        for (int j=z;j<endZ;++j)
            for (int i=x;i<endX;++i) {
                SOCellPos cell{std::int16_t(i),std::int16_t(j)};
                if (!flow.Contains(cell)) continue;
                auto flags=flow.At(cell);
                if (!(flags&0x10)) continue;
                if (remaining && --remaining) continue;
                remaining=step;
                if (costs.At(cell)>=254 || distance>500.f) continue;
                Arrow(cell,flags,distance);
            }
    }
    void Arrow(SOCellPos cell,unsigned flags,float distance) const {
        auto h=view.map.View();
        auto p=h.Point(cell.x,cell.z);
        if (p.y>elevation+10.f || p.y<elevation-10.f) return;
        Color color=(flags&0x40) ? 0xff0000ff:0xff00ff00;
        SCoordsVec2 dir;
        if (flags&0x80) {
            dir={route->mGoalCell.x-p.x,route->mGoalCell.z-p.z};
            NormalizePathDirection(dir);
            if (!(flags&0x40)) color=0xff87ceeb;
        } else {
            dir=PathDirection(flags&15);
            if (!dir.x && !dir.z) return;
        }
        auto q=h.Point(cell.x+1,cell.z+1);
        Vec mid{(q.x-p.x)*.5f+p.x,(q.y-p.y)*.5f+p.y,(q.z-p.z)*.5f+p.z};
        view.out.Line(mid,{dir.x+mid.x,mid.y,dir.z+mid.z},color);
        if (distance<150.f) {
            float dx=-dir.z*.2f,dz=dir.x*.2f;
            view.out.Line({mid.x-dx,mid.y,mid.z-dz},{mid.x+dx,mid.y,mid.z+dz},color);
        }
    }
};
} // namespace

void DebugNavField::Costs(const PathGrid& costs) const {
    Tiles{*this,costs}.Traverse();
}
void DebugNavField::Flow(const NavigationRouteState* state,float elevation,bool debugPaths) const {
    if (state && state->mCosts && state->mPreviousDirections)
        Tiles{*this,*state->mCosts,state,elevation,debugPaths}.Traverse();
}
} // namespace Moho
