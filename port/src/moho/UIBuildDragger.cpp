#include "UIBuildDragger.h"
#include "BoundsReflect.h"
#include "Camera.h"
#include "GridLine.h"
#include "HeightMap.h"
#include "MassInfo.h"
#include "SimResources.h"
#include "GameRules.h"
#include "STIMap.h"
#include "UnitBlueprint.h"
#include "UserWorldInput.h"
#include <algorithm>
#include <cmath>

namespace Moho {
UIBuildDragger::UIBuildDragger(UserOrderContext& orders,UserWorldView& view,
                               WorldOrderServices& services)
    : mStart(orders.view.cursor),mEnd(mStart),mBuilders(orders.builders),mOrders(orders),mView(view),mServices(services) {}

void UIBuildDragger::Motion(const WorldCursor& cursor) {
    auto event=mView.PrimaryEvent(cursor,0);
    auto* bp=event.blueprint ? event.blueprint->AsUnit():nullptr;
    if (bp && HasCoordinates(cursor.position) &&
        mOrders.rules && mOrders.rules->LookupCategory("DRAGBUILD").mSet.Contains(
            unsigned(bp->mBlueprintOrdinal)))
        mEnd=cursor.position;
}

namespace {
SCoordsVec2 CellCenter(const RUnitBlueprint& bp,SOCellPos cell) {
    return {cell.x+.5f*bp.mFootprint.mSizeX,cell.z+.5f*bp.mFootprint.mSizeZ};
}
} // namespace

bool UserWorldView::CanBuildAtCell(const WorldOrderServices& services,const RUnitBlueprint& bp,
                                   SOCellPos cell,BuildSite& site) const {
    return CanBuild(services,bp,CellCenter(bp,cell),site);
}

bool UIBuildDragger::FindSiteAtCell(const RUnitBlueprint& bp,SOCellPos cell,BuildSite& site) const {
    return FindSite(bp,CellCenter(bp,cell),site);
}

bool UIBuildDragger::OffsetSite(const RUnitBlueprint& bp,SCoordsVec2 point,int dx,int dz,
                                  BuildSite& site) const {
    return mView.CanBuild(mServices,bp,{point.x+float(dx),point.z+float(dz)},site);
}

bool UIBuildDragger::FindSite(const RUnitBlueprint& bp,SCoordsVec2 point,BuildSite& site) const {
    BuildSite center=site;
    for (int r=0;float(r)<mSearchRadius;++r) {
        for (int d=0;d<=r;++d) {
            // Visit the axes first, then the eight symmetric points for
            // each inner distance. Corners only need the first four.
            const int first=r && !d ? 2:0;
            const int last=!r ? 0:!d ? 5:d==r ? 3:7;
            const int x[]{-d,-d,d,d,-r,r,-r,r};
            const int z[]{-r,r,-r,r,d,d,-d,-d};
            for (int k=first;k<=last;++k) {
                if (OffsetSite(bp,point,x[k],z[k],site)) return true;
            }
        }
        if (!r) center=site;
    }
    site=center;
    return false;
}

bool UIBuildDragger::SnapDeposit(const RUnitBlueprint& bp,gpg::Vector3 point,BuildSite& site) const {
    site.position=point;
    const auto restriction=bp.mPhysics.mBuildRestriction;
    if ((restriction!=RULEUBR_OnMassDeposit && restriction!=RULEUBR_OnHydrocarbonDeposit) ||
        !mCamera || !mServices.map || !mServices.resources) return false;
    auto type=restriction==RULEUBR_OnMassDeposit?RESTYPE_Mass:RESTYPE_Hydrocarbon;
    gpg::fastvector_n<ResourceDeposit,64> deposits;
    mServices.resources->AppendVisible(mCamera->world,mServices.map->Heights().View(),deposits);
    MassList candidates;
    const SFootprint single{1,1,0,0,0,0,0};
    const auto cursor=mCamera->Project(point);
    for (auto& deposit:deposits) {
        if (deposit.type!=type) continue;
        const auto& r=deposit.area;
        SCoordsVec2 center{(r.x0+r.x1)*.5f,(r.y0+r.y1)*.5f};
        auto pixel=mCamera->Project(single.Position(*mServices.map,center));
        float x=cursor.x-pixel.x,y=cursor.y-pixel.y;
        if (!(std::sqrt(double(x*x+y*y))<=mDisplayWidth*.5*double(mSnapFactor))) continue;
        float dx=point.x-center.x,dz=point.z-center.z;
        candidates.push_back({center,dx*dx+dz*dz});
    }
    SortMassInfo(candidates);
    for (const auto& candidate:candidates)
        if (mView.CanBuild(mServices,bp,candidate.position,site)) return true;
    site.position=point;
    return false;
}

void UIBuildDragger::Commit(const WorldCursor& cursor,unsigned modifiers) {
    auto event=mView.PrimaryEvent(cursor,0);
    if (event.kind!=WorldOrderEvent::Place && event.kind!=WorldOrderEvent::Build) return;
    auto* bp=event.blueprint ? event.blueprint->AsUnit():nullptr;
    if (!bp || !mServices.map) return;
    const bool clear=!(modifiers&0x201) && !mAppend;
    const auto& fp=bp->mFootprint;
    const auto first=SOCellPos::FromCenter({mStart.x,mStart.z},fp.mSizeX,fp.mSizeZ);
    const auto last=SOCellPos::FromCenter({mEnd.x,mEnd.z},fp.mSizeX,fp.mSizeZ);
    bool issued=false;
    auto issue=[&](RUnitBlueprint* unit,const BuildSite& site) {
        SUnitCommand order(UNITCOMMAND_BuildMobile);
        order.mBlueprint=unit;
        order.mTarget={STITARGET_Position,{0xf0000000u},site.position};
        // The original tests the first live builder on every order.
        while (!mBuilders.empty() && !mBuilders.begin()->second.Get())
            mBuilders.erase(mBuilders.begin());                               // 0xa224ac
        auto selected=mOrders.Selected();
        mOrders.Issue(mBuilders.empty()?selected:mBuilders,order,clear && !issued,false);
        issued=true;
    };
    // Commands can call back into the view. The original copies the template
    // before starting the traversal, so later changes only affect future drags.
    const BuildTemplate placement=mServices.buildTemplate?*mServices.buildTemplate:BuildTemplate{}; // 0xa8cdf0
    const auto& entries=placement.mTemplate;
    const auto& physics=bp->mPhysics;
    const float step=entries.empty()?std::max(physics.mSkirtSizeX,physics.mSkirtSizeZ):
        std::abs(last.x-first.x)>std::abs(last.z-first.z)?placement.mWidth:placement.mHeight;
    LineSamples line(first.x,first.z,last.x,last.z,step);
    if (line.remaining<=0) return;
    for (;line.remaining>0;line.Advance()) {
        auto p=line.RoundedPoint();
        SOCellPos cell{std::int16_t(p.x),std::int16_t(p.y)};
        if (entries.empty()) {
            auto center=fp.Center(*mServices.map,cell);
            BuildSite site{center,0};
            SCoordsVec2 point{center.x,center.z};
            const bool inRange=event.kind!=WorldOrderEvent::Build ||
                mView.WithinBuildRange(*mServices.map,*bp,point);
            if ((inRange && SnapDeposit(*bp,center,site)) ||
                !mServices.checkPlacement || FindSite(*bp,point,site))
                issue(bp,site);
        } else {
            for (const auto& entry:entries) {
                auto* unit=mOrders.rules->FindUnit(RResId(entry.name.c_str()));
                if (!unit) continue;
                SCoordsVec2 point{cell.x+.5f+entry.offset.x,cell.z+.5f+entry.offset.z};
                BuildSite site{};
                if (mView.CanBuild(mServices,*unit,point,site) || !mServices.checkPlacement)
                    issue(unit,site);
            }
        }
    }
    if (!issued) return;
    mOrders.SetBuilders({});                                                 // 0xa22b47
    mOrders.NotifyIssued(mOrders.Selected(),SUnitCommand{},clear);
    if (mAfterIssue) mAfterIssue();
}

void UIBuildDragger::End(const WorldCursor& cursor,unsigned modifiers,bool controller) {
    if (mServices.sound) mServices.sound(controller ?
        "SC2/UI/Controller/snd_UI_HUD_Construction_place_click":
        "SC2/SC2/Interface/HUD/snd_UI_HUD_Construction_place_click");
    Motion(cursor);
    Commit(cursor,modifiers);
    mStart=mEnd=InvalidVector3f();
}

void UserWorldInput::BeginBuild(const MauiEvent& event) {
    bool first=!mBuild && !mDrag && !mEdit;
    auto drag=std::make_shared<UIBuildDragger>(mOrders,mView,mServices);
    drag->mKey=event.keyCode;
    drag->mCamera=selection.camera;
    if (selection.camera && selection.camera->size.x>=0 && selection.camera->size.x<0x1p32f)
        drag->mDisplayWidth=unsigned(selection.camera->size.x);
    mBuild=std::move(drag);
    mDrag.reset();
    RestoreEdit();
    if (first && selection.capturePointer) selection.capturePointer(true);
}

void UserWorldInput::CancelBuild() {
    if (!mBuild) return;
    mBuild.reset();
    if (selection.capturePointer) selection.capturePointer(false);
}

bool UserWorldInput::HandleBuild(const MauiEvent& event,const WorldCursor& cursor) {
    // Completion can synchronously start a second drag in the UI. Only
    // release the capture if it still belongs to this gesture.
    auto drag=mBuild;
    if (event.type==MET_MouseMotion) {
        drag->Motion(cursor);
        return true;
    }
    if ((event.type!=MET_ButtonRelease && event.type!=MET_JoystickButtonRelease) ||
        event.keyCode!=drag->mKey) return false;
    try {
        drag->End(cursor,event.modifiers,event.type==MET_JoystickButtonRelease);
    } catch (...) {
        if (mBuild==drag) CancelBuild();
        throw;
    }
    if (mBuild==drag) CancelBuild();
    return true;
}
} // namespace Moho
