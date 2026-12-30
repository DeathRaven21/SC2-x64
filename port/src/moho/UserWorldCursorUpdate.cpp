#include "UserWorldCursor.h"
#include "BoundsReflect.h"
#include "BuildTemplate.h"
#include "CameraImpl.h"
#include "WorldCursorStats.h"
#include "WorldViewSettings.h"
#include "NavigationGoal.h"
#include "SimResources.h"
#include "STIMap.h"
#include "UICommandGraph.h"
#include "UnitBlueprint.h"
#include "UserCommandMode.h"
#include "UserFrame.h"
#include "UserPicking.h"
#include "UserWorldInput.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
void SnapResource(WorldCursor& hit,const WorldOrderEvent& event,
                  const WorldOrderServices& services,const draw::Camera& camera) {
    if (!services.resources || !services.map ||
        (event.kind!=WorldOrderEvent::Place && event.kind!=WorldOrderEvent::Build)) return;
    auto* bp=event.blueprint?event.blueprint->AsUnit():nullptr;
    if (!bp) return;
    EResourceType resource;
    switch (bp->mPhysics.mBuildRestriction) {
    case RULEUBR_OnMassDeposit: resource=RESTYPE_Mass; break;
    case RULEUBR_OnHydrocarbonDeposit: resource=RESTYPE_Hydrocarbon; break;
    default: return;
    }
    auto p=hit.position;
    auto v=camera.pixel;
    float scale=((p.z*v.z+p.y*v.y)+p.x*v.x)+v.w;
    using S=WorldViewSettings;
    float pixels=std::min(S::maxExtractSnapPixels,S::extractSnapTolerance/scale);
    float radius=std::max(pixels,S::minExtractSnapPixels)*scale;
    auto cell=FootprintCell(bp->mFootprint,p);
    Vector2i center{};
    if (!services.resources->Nearest({cell.x,cell.z},center,radius,resource)) return;
    SOCellPos site{std::int16_t(center.x),std::int16_t(center.y)};
    hit.position=site.Center(*services.map,bp->mFootprint.mOccupancyCaps,1,1);
}

bool PadHover(WorldCursorState& state,WorldCursor& hit,UserEntity* candidate,
              const UserCommandMode& mode) {
    using S=WorldViewSettings;
    if (!candidate || !state.padSnap || !S::magnetismEnable ||
        mode.name=="build" || mode.name=="buildanchored")
        return false;
    auto* bp=candidate->mBlueprint?candidate->mBlueprint->AsUnit():nullptr;
    bool mobile=bp && bp->Query10();
    float extent=bp ? .5f*std::max(bp->mFootprint.mSizeX,bp->mFootprint.mSizeZ) : 0.f;
    float radius=extent+S::magnetismInRange;
    if (mobile) radius*=bp->mAir.mCanFly?S::magnetismAirRangeMod:S::magnetismMobileRangeMod;
    auto d=candidate->mPosition-hit.position;
    if (draw::Sqrt(d.z*d.z+d.x*d.x)>radius) return false;
    if (state.padTarget && !state.padTarget(candidate)) return false;
    float threshold=mobile ? extent : .25f;
    state.nearTarget.Set(candidate);
    if (draw::Sqrt((d.x*d.x+d.y*d.y)+d.z*d.z)<threshold) {
        state.locked.Set(candidate);
        state.onTarget=true;
        // Mobile lock leaves the precise pick intact and clears the pad cue.
        if (mobile) return false;
    }
    if (state.allowTargets) hit.target.Set(candidate);
    return true;
}
} // namespace

void UserWorldInput::UpdateCursor(WorldCursorState& state,draw::Point2 screen) {
    bool controller=mServices.controller;
    if (controller && !state.padFocus) return;
    auto* view=selection.camera;
    if (!view) throw std::logic_error("cursor requires an active view camera");
    if (controller) screen={float(unsigned(view->size.x)/2),float(unsigned(view->size.y)/2)};
    WorldCursor hit;
    hit.feedback={screen.x,screen.y,0};
    auto* impl=dynamic_cast<CameraImpl*>(camera);
    if (state.terrain) hit.position=state.terrain(screen);
    // WorldView passes true to the camera's ScreenToWorld (0xc20e40).
    // Include the plane beyond the height field. Otherwise a wheel event
    // over the margins reuses the last on-map pointer at strategic zoom.
    else if (impl && impl->tracking.terrain) hit.position=impl->ScreenToWorld(screen,true);
    else if (mServices.map) hit.position=mServices.map->TraceHeightField(view->ScreenRay(screen));
    else throw std::logic_error("cursor requires a terrain query");
    hit.valid=controller || HasCoordinates(hit.position);
    bool active=state.focused && !state.blocked;
    auto display=[&](const WorldCursor& cursor) {
        if (state.display) state.display(cursor);
        else if (mServices.map && impl) UpdateCursorStats(*impl,mServices.map->Heights(),cursor);
    };
    // A ray that misses the surface clears the HUD but preserves the last world cursor.
    if (active && !hit.valid) {
        display(hit);
        return;
    }
    if (active) {
        auto pick=[&](float radius)->UserEntity* {
            if (state.pick) return state.pick(screen,radius);
            if (!state.receiver) return nullptr;
            float distance=camera?camera->Distance():state.viewDistance;
            return state.receiver->Pick(*view,screen,distance,radius,state.fraction);
        };
        auto* precise=pick(draw::SelectTolerance);
        if (state.allowTargets) {
            hit.target.Set(precise);
            if (state.allowCommands && mGraph && mGraph->Visible())
                hit.hoveredCommand=mGraph->Pick(*view,screen);
        }
        auto* nearby=pick(WorldViewSettings::magnetismInRange);
        if (dynamic_cast<UserUnit*>(nearby) && state.locked.Get()!=nearby &&
            ((nearby->mId.value>>20)&255u)==mOrders.view.army) state.onTarget=false;
        auto mode=GetUserCommandMode(mOrders.view.lua);
        if (!controller || !PadHover(state,hit,nearby,mode)) {
            if (state.padTarget) state.padTarget(nullptr);
        }
        // The original resolves the active command against the prior sample.
        if (!controller) {
            // The PC samples the current build template (0xa8cdf0) before
            // snapping a single extractor. Hosts without a template service
            // can provide the viewport flag directly.
            const auto* placement=mServices.buildTemplate;
            const bool templated=placement ? !placement->mTemplate.empty() : state.templateActive;
            if (!templated) SnapResource(hit,mView.PrimaryEvent(state.current,0),mServices,*view);
        }
    }
    state.current=hit;
    mOrders.SetWorldCursor(hit.position,hit.target.Get(),hit.feedback);
    if (active) display(state.current);
}
} // namespace Moho
