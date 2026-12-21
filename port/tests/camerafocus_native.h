#pragma once
#include "../src/moho/CameraImpl.h"
#include "../src/moho/DrawBox.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "camerafocus_fixture.h"

namespace camfocus {
using namespace Moho;
struct Driver : Listener<const CameraTrackingEvent&> {
    UserUnit units[4];
    STIMap terrain;
    CameraImpl c{side,side};
    Vector3 cursor{};
    Driver(const Trial& t,const HeightMap& heights) : terrain(heights) {
        terrain.SetWater(t.n%3==1,1.25f);
        c.playable={12,10,228,220};
        c.controller=t.controller;
        c.lockFocus=t.lockFocus;
        c.lockFov=t.lockFov;
        c.settings.nearFov=43;
        c.settings.farFov=70;
        c.SetViewport({4,6},{800,600});
        c.SetFov(1);
        c.SetAngles(t.yaw,t.tilt);
        c.targetYaw=2.75f;
        c.targetPitch=.85f;
        c.distance=77;
        c.SetTargetDistance(90);
        auto& track=c.tracking;
        track.terrain=&terrain;
        track.entityBoxExpand=t.expand;
        track.bounds=[&t](const UserUnit& unit,draw::Box3f& box) {
            box=draw::TransformBox(t.Model(),{{1,0,0,0},unit.mPosition});
            return true;
        };
        track.clock=[&t]{ return t.Time(); };
        track.setCursor=[this](Vector3 p){ cursor=p; };
        track.customTangents=t.custom;
        track.complete.Set(true);
        track.changes.Subscribe(*this);
        for (U j=0;j<4;++j) {
            units[j].mPosition=t.Unit(j);
            units[j].mId={100+j};
        }
    }
    void OnEvent(const CameraTrackingEvent& event) override {
        std::printf("%s%d ",event.camera.c_str(),int(event.tracking));
    }
    void FocusPosition(Vector3 v,float seconds) { c.FocusPosition(v,seconds); }
    void FocusBounds(Box b,float seconds) { c.FocusBounds(b,seconds); }
    void FocusEntity(float seconds) { c.FocusEntity(units+1,seconds); }
    void Move(const Trial& t) { c.MoveTo(t.point,-t.yaw,t.tilt+.033f,t.distance,t.lens,t.seconds); }
    void MoveFov(float lens,float seconds) { c.MoveToFov(lens,seconds); }
    void MoveRange(float range,float seconds) { c.MoveToDistance(range,seconds); }
    void Rates(float a,float b) { c.SetOrbitRates(a,b); }
    void Zoom(float d,float steps) { c.SetZoomRequest(d,steps); }
    void Select(U mask,float seconds,bool track) {
        UserSelection selected;
        for (U j=0;j<4;++j) if (mask&(1u<<j)) selected.try_emplace(units+j,units+j);
        c.FocusSelection(selected,track,30,seconds);
    }
    void Next() { c.NextEntity(); }
    void Expire(U id) { WEAK_InvalidateAll(units[id].UserEntity::mWeakHead); }
    void Stop() { c.StopTracking(); }
    void Report() {
        auto& s=c.tracking;
        Print(c.mode);Print(U(c.Rotated()));Print(c.Distance());Print(c.TargetDistance());
        Print(c.Focus());Print(c.goal);Print(c.Fov());Print(s.targetFov);
        Print(c.Pitch());Print(c.Yaw());Print(c.targetPitch);Print(c.targetYaw);
        Print(s.box);Print(cursor);Print(s.turnsPerSecond);Print(s.distancePerSecond);
        Print(s.start.focus);Print(s.start.distance);Print(s.duration);Print(s.rotationDuration);
        Print(s.startTime);Print(s.start.pitch);Print(s.start.yaw);Print(s.start.fov);
        Print(s.outgoing.focus);Print(s.incoming.focus);
        Print(s.outgoing.yaw);Print(s.incoming.yaw);Print(s.outgoing.pitch);Print(s.incoming.pitch);
        Print(s.outgoing.distance);Print(s.incoming.distance);Print(s.outgoing.fov);Print(s.incoming.fov);
        Print(c.lastWheel);Print(U(s.complete.mSet));
        Print(U(s.subjects.size()));
        auto* entity=c.TrackedEntity();
        Print(entity ? entity->mId.value : 0u);
    }
};
} // namespace camfocus
