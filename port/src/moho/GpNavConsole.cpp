#include "GpNavConsole.h"
#include "CameraList.h"
#include "EntityDB.h"
#include "NavigationConsole.h"
#include "NavigationManager.h"
#include "ScmResource.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UserFrame.h"
#include "UserPicking.h"
#include <limits>
#include <stdexcept>

namespace Moho {
GpNavConsole::GpNavConsole(Console& console,SimConsoleContext& view,
                           NavigationDebugCommands& navigation,const CameraList& cameras)
    : mConsole(console),mView(view),mNavigation(navigation),mCameras(cameras),
      mOverlay(console,"gpnav_Overlay","Toggle gpnav overlay.",
               [this](const ConsoleArgs&) { Toggle(); }),
      mTolerance(console,"ui_SelectTolerance",
                 "Sets the unit click tolerance (in pixels) for selection.  Increase this to make units have a larger selection box.",
                 draw::SelectTolerance) {}

GpNavConsole::Session::Session(GpNavConsole& host,Sim& s)
    : owner(host),sim(s),manager(dynamic_cast<NavigationManager*>(s.mGroupPlanner)) {
    if (host.mSession) throw std::logic_error("navigation console already bound");
    host.mSession=this;
    if (host.mNavigation.manager!=manager) host.mNavigation.debugAgent=0;
    host.mNavigation.manager=manager;
}

GpNavConsole::Session::~Session() {
    owner.SetDebugUnit(nullptr);
    owner.mNavigation.manager=nullptr;
    owner.mSession=nullptr;
}

void GpNavConsole::SetDebugUnit(Unit* unit) {
    if (auto* manager=mSession->manager)
        manager->SelectDebugAgent(mNavigation,unit ? unit->mNavigationAgent : nullptr);
    mSession->sim.mDebugUnit.Set(unit);
}

namespace {
Unit* Resolve(const Sim& sim,EntId id) {
    auto* e=sim.mEntities ? sim.mEntities->Find(id) : nullptr;
    auto* unit=e ? e->AsUnit() : nullptr;
    return unit && unit->mNavigationAgent ? unit : nullptr;
}
}

Unit* GpNavConsole::Pick(const draw::Camera& camera,float distance) const {
    auto* frame=mView.frames;
    if (!frame) return nullptr;
    const draw::Point2 screen{mView.pointerX,mView.pointerY};
    const float r=draw::SelectTolerance;
    auto frustum=camera.Selection({screen.x-r,screen.y-r,screen.x+r,screen.y+r});
    auto line=camera.ScreenRay(screen);
    gpg::fastvector_n<void*,20> hits;
    frame->Scene().Query(distance>150.f?0x100:0x300,frustum,hits);
    auto* focus=frame->Player().Army(mView.army);
    Unit* best=nullptr;
    bool bestUnit=false;
    float closest=std::numeric_limits<float>::max();
    const float fraction=mSession->fraction;
    for (auto* hit:hits) {
        auto* e=static_cast<UserEntity*>(hit);
        auto* unit=dynamic_cast<UserUnit*>(e);
        if (e->mDead && (!unit || !unit->HasState(UNITSTATE_Resurrectable))) continue;
        if ((bestUnit && !unit) || (unit && (unit->mFlags698&0x20))) continue;
        if (frame->Player().Army((e->mId.value>>20)&255u)!=focus) continue;
        auto* candidate=Resolve(mSession->sim,e->mId);
        if (!candidate) continue;
        auto it=frame->Entries().find(e->mId.value);
        if (it==frame->Entries().end() || it->second.object.get()!=e) continue;
        const auto& record=it->second;
        if (record.data.mScmResource && e->mBlueprint) {
            // The debug pick tests the unexpanded visual selection box.
            const auto* bounds=&record.data.mScmResource->Bounds();
            auto box=record.pose.Selection(record.data,fraction,bounds,e->mBlueprint);
            if (!draw::IntersectsLine(line,box)) continue;
        }
        auto p=record.pose.Interpolate(record.data,fraction).position;
        auto delta=camera.Project(p)-screen;
        const float d=delta.x*delta.x+delta.y*delta.y;
        if (d<closest || (best && unit && !bestUnit)) {
            closest=d;
            best=candidate;
            bestUnit=unit!=nullptr;
        }
    }
    return best;
}

Unit* GpNavConsole::Selected() const {
    // 0xa8c1f0 first snapshots the unit IDs and prunes expired weak links.
    std::vector<EntId> ids;
    for (auto it=mView.selected.begin();it!=mView.selected.end();) {
        auto* e=it->second.Get();
        if (!e) {
            it=mView.selected.erase(it);
            continue;
        }
        if (dynamic_cast<UserUnit*>(e)) ids.push_back(e->mId);
        ++it;
    }
    for (auto id:ids)
        if (auto* unit=Resolve(mSession->sim,id)) return unit;
    return nullptr;
}

void GpNavConsole::Toggle() {
    if (!mView.session) return;
    if (mSession && mSession->manager) {
        Unit* unit=nullptr;
        if (mSession->cursorValid) {
            if (mSession->camera) unit=Pick(*mSession->camera,mSession->distance);
            else if (auto* camera=mCameras.Find("WorldCamera"))
                unit=Pick(camera->View(),camera->Distance());
        }
        SetDebugUnit(unit ? unit : Selected());
    }
    mConsole.Execute("dbg gpnav");
}
} // namespace Moho
