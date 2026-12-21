#include "CreationSite.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "BoundsTree.h"
#include "CommandDestination.h"
#include "GridLine.h"
#include "BuildOccupancy.h"
#include "NavigationGoal.h"
#include "PointBoxDistance.h"
#include "Sim.h"
#include "SimResources.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "gpg/RectOps.h"
#include <algorithm>
#include <climits>
#include <cmath>

namespace Moho {
namespace {
int Integer(float n) { return n>=-0x1p31f && n<0x1p31f ? int(n):INT_MIN; }
gpg::Rect2i Padded(const RUnitBlueprint& bp,SCoordsVec2 center) {
    auto area=bp.SkirtBounds(center);
    return {Integer(std::floor(area.x0-1.f)),Integer(std::floor(area.y0-1.f)),
            Integer(std::ceil(area.x1+1.f)),Integer(std::ceil(area.y1+1.f))};
}
draw::Box3f SiteBox(const gpg::Rect2i& area) {
    auto mid=[](int a,int b) { return float(int(unsigned(a)+unsigned(b)))*.5f; };
    auto radius=[](int a,int b) { return float(int(unsigned(b)-unsigned(a)))*.5f; };
    auto axes=draw::RotationAxes({0,0,0,1});
    return draw::LoadBox({mid(area.x0,area.x1),0,mid(area.y0,area.y1)},axes.row,
                         {radius(area.x0,area.x1),500,radius(area.y0,area.y1)});
}
} // namespace

bool IsCreationSiteClear(const Sim& sim,Unit* except,const gpg::Rect2i& area) {
    if (!sim.mOccupancy) return false;
    auto box=SiteBox(area);
    gpg::fastvector_n<SpatialHit,10> hits;
    sim.mOccupancy->QueryOrientedBox(box,0x100,hits);
    gpg::Rect2f rect{float(area.x0),float(area.y0),float(area.x1),float(area.y1)};
    for (auto& hit:hits) {
        auto* u=hit.entity->AsUnit();
        if (!u || u->IsDead() || u==except || u->mVariable.mLayer==LAYER_Air ||
            u->HasCategory("UPGRADEMODULE")) continue;
        if (!u->HasUnitMotion() && (!u->GetUnitBlueprint() ||
            !gpg::Overlaps(rect,UnitSkirtBounds(*u)))) continue;
        if (!except || !except->mTransport || !except->mTransport->Contains(u)) return false;
    }
    return true;
}

namespace {
bool ExitCell(const Sim& sim,Unit& unit,const gpg::Rect2i& area,const draw::Box3f& box,SOCellPos& out) {
    auto* fp=unit.GetFootprint();
    if (!fp) return false;
    const auto& grid=*sim.mOccupancy;
    auto accept=[&](float x,float z) {
        auto cell=SOCellPos::FromCenter({x,z},fp->mSizeX,fp->mSizeZ);
        auto bounds=fp->Bounds(cell);
        if (gpg::Intersects(bounds,area)) return false;
        int layers=grid.map.FootprintLayers(cell,*fp);
        if (unit.mVariable.mLayer==LAYER_Water) layers&=~LAYER_Sub;
        if (!grid.Layers(cell,*fp,layers) || !CommandAreaClear(unit,bounds) ||
            !IsCreationSiteClear(sim,&unit,bounds)) return false;
        ReserveCommandArea(unit,bounds,false);
        out=cell;
        return true;
    };

    auto& position=unit.GetPosition();
    gpg::Vector3 direction{position.x-box.center.x,0,position.z-box.center.z};
    if (!draw::CompareVectorBytes(direction,{})) direction.z=1;
    else draw::Normalize(direction);
    float half=std::max(box.extent.x,box.extent.z);
    GridLine line(position.x+.5f,position.z+.5f,
                  position.x+direction.x*half*3+.5f,position.z+direction.z*half*3+.5f,1);
    for (float v:{line.x0,line.y0,line.x1,line.y1})
        if (!(v>=-0x1p31f && v<0x1p31f)) return false;
    do {
        if (accept(float(line.cellX^line.maskX),float(line.cellY^line.maskY))) return true;
        float sx=(float(line.cellX+1)-line.x1)*line.dy;
        float sy=(float(line.cellY+1)-line.y1)*line.dx;
        if (sy>sx) ++line.cellX;
        else ++line.cellY;
    } while (float(line.cellX)<=line.x1 && float(line.cellY)<=line.y1);

    int step=4*std::max(fp->mSizeX,fp->mSizeZ);
    for (int r=1,attempts=0;attempts<900;++r) {
        for (int x=-r;x<=r;++x) {
            int dz=(x==-r || x==r)?1:2*r;
            for (int z=-r;z<=r;z+=dz) {
                ++attempts;
                if (accept(position.x+float(step*x),position.z+float(step*z))) return true;
            }
        }
    }
    return false;
}
} // namespace

void EvacuateCreationSite(const Sim& sim,const SimArmy* army,const gpg::Rect2i& area) {
    if (!sim.mOccupancy) return;
    auto box=SiteBox(area);
    gpg::fastvector_n<SpatialHit,10> hits;
    sim.mOccupancy->QueryOrientedBox(box,0x100,hits);
    gpg::fastvector_n<Unit*,2> movers;
    for (auto& hit:hits) {
        auto* u=hit.entity->AsUnit();
        if (!u || !u->HasUnitMotion()) continue;
        if (!u->mUnknown9AF && draw::CompareVectorBytes(u->GetPosition(),u->mVariable.mTransform44.position))
            continue;
        if (u->mVariable.mLayer==LAYER_Air || u->IsDead() || u->mArmy!=army) continue;
        movers.InsertRange(movers.end(),&u,&u+1);
    }

    // Keep every reservation until all movers have chosen destinations.
    // The original final loop releases all selected units, even on a miss.
    struct Cleanup {
        gpg::fastvector<Unit*>& units;
        ~Cleanup() { for (auto* u:units) ReleaseCommandArea(*u); }
    } cleanup{movers};
    for (auto* u:movers) {
        SOCellPos cell{};
        if (ExitCell(sim,*u,area,box,cell) && u->mNavigator)
            u->mNavigator->SetGoal(NavigationGoal(cell),false);
    }
}

bool FindCreationSite(const Sim& sim,const RUnitBlueprint& bp,const SFootprint& initial,
                      SCoordsVec2& point,int step,bool fullMap,bool checkUnits,
                      bool padSkirt,const CommandLine* args) {
    if (!sim.mMap || !sim.mOccupancy || !sim.mResources) return false;
    auto accept=[&](SCoordsVec2 p,const SFootprint& fp) {
        // Even in the outer rings the map check uses the original point.
        if (!WithinMap(*sim.mMap,{point.x,0,point.z},float(step),fullMap)) return false;
        BuildSite site{};
        if (!sim.mOccupancy->CanBuild(bp,fp,p,*sim.mResources,site,false,args)) return false;
        if (checkUnits && !IsCreationSiteClear(sim,nullptr,
                padSkirt ? Padded(bp,p):bp.mFootprint.Bounds(p))) return false;
        point={site.position.x,site.position.z};
        return true;
    };
    if (accept(point,initial)) return true;
    // Finish the current square before testing the 900-attempt budget.
    for (int r=1,attempts=0;attempts<900;++r) {
        for (int x=-r;x<=r;++x) {
            int dz=(x==-r || x==r) ? 1:2*r;
            for (int z=-r;z<=r;z+=dz) {
                ++attempts;
                float cx=point.x+float(int(unsigned(x)*unsigned(step)));
                float cz=point.z+float(int(unsigned(z)*unsigned(step)));
                if (accept({cx,cz},bp.mFootprint)) return true;
            }
        }
    }
    return false;
}

bool FindCreationSite(const Sim& sim,const RUnitBlueprint& bp,SCoordsVec2& point,int step,
                      bool fullMap,bool checkUnits,bool padSkirt,const CommandLine* args) {
    return FindCreationSite(sim,bp,bp.mFootprint,point,step,fullMap,checkUnits,padSkirt,args);
}
} // namespace Moho
