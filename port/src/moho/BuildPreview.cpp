#include "PlacementOverlay.h"
#include "ArmyVariableData.h"
#include "BoundsReflect.h"
#include "Camera.h"
#include "CommandPath.h"
#include "GameRules.h"
#include "GridLine.h"
#include "HeightMap.h"
#include "PrimitiveBatch.h"
#include "QuadPrimitives.h"
#include "ProjectileBlueprint.h"
#include "STIMap.h"
#include "UIBuildDragger.h"
#include "UnitBlueprint.h"
#include "gpg/RectOps.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho::draw {
namespace {
using Vec=gpg::Vector3;
constexpr unsigned green=0xd800d800,red=0xd8d80000,rebuild=0xd80c38ff;
const SSTIArmyVariableData* Owner(const UserOrderContext& orders) {
    const auto index=orders.view.army;
    return index<orders.armies.size()?orders.armies[index]:nullptr;
}
bool Water(const RUnitBlueprint& bp,const SSTIArmyVariableData* army) {
    return bp.mPhysics.mCanIgnoreWaterBuildCap && army && army->mUnknown10D;
}
bool Path(const UserOrderContext& orders,const WorldOrderServices& services,
          const gpg::Rect2f& area,bool water) {
    return PathClearForBuild(orders.paths,services.waterChecks,
                             {int(area.x0),int(area.y0),int(area.x1),int(area.y1)},water);
}
bool Rebuilding(const UserOrderContext& orders,const RUnitBlueprint& bp,Vec position) {
    const auto& ids=bp.mEconomy.mRebuildBonusIds;
    if (ids.empty()) return false;
    // The prop tree is layer 0x200. The same player objects also live in
    // the ID table, including props which have no Unit interface.
    auto skirt=bp.SkirtBounds({position.x,position.z});
    for (auto& pair:orders.entities) {
        auto* e=pair.second;
        if (!e) continue;
        auto* prop=dynamic_cast<RPropBlueprint*>(e->mBlueprint);
        if (!prop) continue;
        auto p=e->mPosition;
        if (p.x<skirt.x0 || p.x>skirt.x1 || p.z<skirt.y0 || p.z>skirt.y1) continue;
        float x=position.x-p.x,z=position.z-p.z;
        if (z*z+x*x<1.e-6f && std::find(ids.begin(),ids.end(),prop->mEconomy.mAssociatedUnitBP)!=ids.end())
            return true;
    }
    return false;
}
bool Affordable(UserOrderContext& orders,const UIBuildDragger& drag,
                const RUnitBlueprint& bp,unsigned count) {
    UserSelection ordinary;
    if (drag.mBuilders.empty()) ordinary=orders.Selected();
    const auto& selected=drag.mBuilders.empty()?ordinary:drag.mBuilders;
    const UserUnit* builder=nullptr;
    for (auto& item:selected) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (!unit) continue;
        if (builder) return false;
        builder=unit;
    }
    auto* army=Owner(orders);
    if (!builder || !army) return false;
    const auto& v=builder->mUnitVariable.mAttributes.mValues;
    const auto& funds=army->mEconomy.mValues[0];
    const float scale=float(count);
    return funds.mEnergy>=v[21]*bp.mEconomy.mEnergyValue*scale &&
           funds.mMass>=v[22]*bp.mEconomy.mMassValue*scale;
}
bool Inside(gpg::Rect2i r,Vec p) {
    return int(p.x)>=r.x0 && int(p.z)>=r.y0 && int(p.x)<r.x1 && int(p.z)<r.y1;
}
} // namespace

BuildGhost BuildPreview::Site(const UIBuildDragger& drag,const WorldOrderEvent& event,
                              Vec point,unsigned count) const {                 // 0xa53a70
    auto* bp=event.blueprint?event.blueprint->AsUnit():nullptr;
    BuildGhost ghost{bp,point,red,PlacementState::Blocked};
    if (!bp || !services.map || !services.resources) return ghost;
    const SCoordsVec2 center{point.x,point.z};
    auto& physics=bp->mPhysics;
    bool water=Water(*bp,Owner(orders)) || (physics.mBuildOnLayerCaps&LAYER_Water);
    if (physics.mBuildRestriction!=RULEUBR_OnMassDeposit &&
        !Path(orders,services,bp->SkirtBounds(center),water)) return ghost;
    BuildSite site{point,0};
    if (!drag.SnapDeposit(*bp,point,site)) {
        bool range=event.kind!=WorldOrderEvent::Build || view.WithinBuildRange(*services.map,*bp,center);
        bool allowed=view.CanBuild(services,*bp,center,site);
        ghost.position=site.position;
        if (!range || !allowed) return ghost;
    }
    ghost.position=site.position;
    ghost.color=Rebuilding(orders,*bp,site.position)?rebuild:green;
    ghost.state=services.checkPlacement && !Affordable(orders,drag,*bp,count)?
        PlacementState::Unaffordable:PlacementState::Valid;
    return ghost;
}

BuildGhost BuildPreview::TemplateSite(const RUnitBlueprint& bp,Vec point) const { // 0xa540d0
    BuildSite site{point,0};
    bool ok=view.CanBuild(services,bp,{point.x,point.z},site) || !services.checkPlacement;
    return {&bp,site.position,ok?green:red,ok?PlacementState::Valid:PlacementState::Blocked};
}

bool BuildPreview::Clear(const gpg::Rect2f& area,bool water,bool checkPath) const { // 0xab8c10
    if (!services.map || (checkPath && !Path(orders,services,area,water))) return false;
    auto& r=services.map->PlayableArea();
    if (!(r.x0+2<area.x0 && r.y0+2<area.y0 && area.x1<r.x1-2 && area.y1<r.y1-2)) return false;
    constexpr auto h=std::numeric_limits<float>::max();
    gpg::AxisAlignedBox box{{area.x0-8,-h,area.y0-8},{area.x1+8,h,area.y1+8}};
    auto overlaps=[&](const UserUnit* unit) {
        if (!unit || !(unit->mFlags698&8) || !unit->mBlueprint) return false;
        auto* bp=unit->mBlueprint->AsUnit();
        if (!bp || (bp->Query10() && !unit->mBeingBuilt)) return false;
        auto p=unit->mPosition;
        return gpg::Overlaps(area,bp->SkirtBounds({p.x,p.z}));
    };
    if (services.queryUnits) {
        for (auto* unit:services.queryUnits(box,0x100)) if (overlaps(unit)) return false;
    } else {
        for (const auto& item:orders.entities) {
            auto* unit=dynamic_cast<UserUnit*>(item.second);
            if (!unit) continue;
            auto p=unit->mPosition;
            if (p.x>=box.low.x && p.z>=box.low.z && p.x<=box.high.x && p.z<=box.high.z &&
                overlaps(unit)) return false;
        }
    }
    for (const auto& item:orders.commands.mCommands) {
        const auto& cmd=item.second;
        if (cmd.Type()!=UNITCOMMAND_BuildMobile) continue;
        auto* bp=dynamic_cast<const RUnitBlueprint*>(cmd.mConstant.mBlueprint);
        if (!bp) continue;
        auto p=cmd.Target(orders.entities).Position();
        if (gpg::Overlaps(area,bp->SkirtBounds({p.x,p.z}))) return false;
    }
    return true;
}

bool BuildPreview::Tile(const RUnitBlueprint& bp,const gpg::Rect2f& cell,bool water) const {
    if (!services.map || !services.resources) return false;                    // 0xab8fe0
    auto fp=bp.mFootprint;
    fp.mSizeX=fp.mSizeZ=1;
    BuildSite tile{};
    return services.map->CanBuild(bp,fp,{cell.x0,cell.y0},*services.resources,tile,
                                  Water(bp,Owner(orders)),services.options,&cell) &&
           Clear(cell,water,bp.mPhysics.mBuildRestriction==RULEUBR_OnMassDeposit);
}

void BuildPreview::Collect(const WorldOrderEvent& event,const UIBuildDragger& drag,
                           std::vector<BuildGhost>& out) const {               // 0xa515f0
    out.clear();
    if (event.kind!=WorldOrderEvent::Place && event.kind!=WorldOrderEvent::Build) return;
    auto* bp=event.blueprint?event.blueprint->AsUnit():nullptr;
    if (!bp || !services.map) return;
    const auto& map=*services.map;
    auto start=drag.mStart,end=drag.mEnd;
    if (!HasCoordinates(start)) start=end=event.position;
    if (!HasCoordinates(start) || !HasCoordinates(end)) return;
    const auto& fp=bp->mFootprint;
    auto a=SOCellPos::FromCenter({start.x,start.z},fp.mSizeX,fp.mSizeZ);
    auto b=SOCellPos::FromCenter({end.x,end.z},fp.mSizeX,fp.mSizeZ);
    const auto& physics=bp->mPhysics;
    const BuildTemplate placement=services.buildTemplate?*services.buildTemplate:BuildTemplate{};
    const auto& entries=placement.mTemplate;
    float step=entries.empty()?std::max(physics.mSkirtSizeX,physics.mSkirtSizeZ):
        std::abs(b.x-a.x)>std::abs(b.z-a.z)?placement.mWidth:placement.mHeight;
    if (!(step>0) && (a.x!=b.x || a.z!=b.z)) return;
    LineSamples line(a.x,a.z,b.x,b.z,step);
    for (;line.remaining>0;line.Advance()) {
        auto sample=line.RoundedPoint();
        SOCellPos cell{std::int16_t(sample.x),std::int16_t(sample.y)};
        if (entries.empty()) {
            auto p=fp.Center(map,cell);
            if (!Inside(map.PlayableArea(),p)) break;
            out.push_back(Site(drag,event,p,unsigned(out.size())+1));
        } else if (orders.rules) {
            const float x=cell.x+.5f,z=cell.z+.5f;
            Vec base{x,map.SurfaceHeight(x,z),z};
            for (const auto& item:entries) {
                auto* type=orders.rules->FindUnit(RResId(item.name.c_str()));
                auto p=base+item.offset;
                if (type && Inside(map.PlayableArea(),p)) out.push_back(TemplateSite(*type,p));
            }
        }
    }
}

unsigned BuildPreview::Draw(BuildOrderTarget& target,const Camera& camera,const RUnitBlueprint& root,
                            const std::vector<BuildGhost>& ghosts,const std::vector<UserEntity*>& visible,
                            float fadeDistance) const {                          // 0xa541d0
    if (!services.map) return 0;
    const auto& map=*services.map;
    const auto& heights=map.Heights().View();
    auto& batch=target.Queue();
    target.Select("TAlphaBlendLinearSampleNoDepth");
    batch.SetTransforms(camera.matrices.view,camera.matrices.projection);
    target.White();
    const auto& d=camera.scaled;
    for (auto* e:visible) {
        auto* unit=dynamic_cast<UserUnit*>(e);
        if (!unit || unit->mDead || !unit->mBlueprint || unit->mBlueprint->Query10() ||
            unit->HasCategory(orders.rules,"UPGRADEMODULE")) continue;
        auto* bp=unit->mBlueprint->AsUnit();
        auto p=unit->mPosition;
        if (bp && (d.y*p.y+d.z*p.z)+d.x*p.x+d.w<fadeDistance)
            DrawBuildFootprint(batch,camera,*bp,p,green,&heights,map);
    }

    unsigned cells=0;
    for (const auto& ghost:ghosts) {
        const auto& bp=*ghost.blueprint;
        Vec p=ghost.position;
        DrawBuildFootprint(batch,camera,bp,p,ghost.color,&heights,map);
        auto skirt=bp.SkirtBounds({p.x,p.z});
        const float h=std::max({p.y,float(heights.Sample(p.x,p.z)+.1f),map.WaterElevation()});
        bool water=Water(root,Owner(orders)) || (bp.mPhysics.mBuildOnLayerCaps&LAYER_Water);
        for (float x=skirt.x0;x<skirt.x1;++x) {
            for (float z=skirt.y0;z<skirt.y1;++z) {
                bool ok=Tile(bp,{x,z,x+1,z+1},water);
                unsigned c;
                if (ok) c=ghost.color==green || ghost.color==red ? 0x3300d800:
                    0x33000000|(ghost.color&0xffffff);
                else c=ghost.color==green ? 0x33f0b800:0x33d80000;
                batch.DrawQuad({{x,h,z},c,{0,0}},{{x+1,h,z},c,{0,1}},
                               {{x+1,h,z+1},c,{1,1}},{{x,h,z+1},c,{1,0}});
                ++cells;
            }
        }
    }
    batch.Flush();
    return cells;
}

unsigned BuildPreview::DrawCursor(BuildOrderTarget& target,const Camera& camera,
                                  const WorldOrderEvent& event,const std::vector<BuildGhost>& ghosts,
                                  const std::vector<UserEntity*>& visible,float fadeDistance,
                                  bool shift) const {
    if (!services.map) return 0;
    if (!shift) DrawBuildOrders(target,camera,orders.commands,orders.entities,*services.map);
    auto* root=event.blueprint?event.blueprint->AsUnit():nullptr;
    unsigned count=root?Draw(target,camera,*root,ghosts,visible,fadeDistance):0;
    if (event.kind==WorldOrderEvent::Build) {
        auto selected=orders.Selected();
        for (auto& item:selected) {
            auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
            auto* bp=unit && unit->mBlueprint?unit->mBlueprint->AsUnit():nullptr;
            if (!bp || !(bp->mEconomy.mMaxBuildDistance>0)) continue;
            auto& batch=target.Queue();
            DrawCircleBand(batch,unit->mPosition,{0,1,0},bp->mEconomy.mMaxBuildDistance);
            batch.Flush();
            break;
        }
    }
    return count;
}
} // namespace Moho::draw
