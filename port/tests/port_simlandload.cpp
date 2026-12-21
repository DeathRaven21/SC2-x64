#include "simload_native.h"
#include "simlandload_fixture.h"
#include "../src/moho/CommandCallLandTransport.h"
#include "../src/moho/EntitySpatial.h"

namespace simlandload {
using namespace Moho;
struct Client : World {
    using World::World;
    void Prepare(Scenario which,U index,float height) {
        drive.bp.mSizeY=height;
        if (which!=NoSlot) Check(p->Reserve(u,index));
        if (which==Hull || which==MissingHull) drive.bp.mFootprint.mSizeX=2;
        if (which==Hull) {
            v.mSpatial=std::make_unique<EntitySpatialState>();
            v.mSpatial->entry=std::make_unique<SpatialEntry>(db,0x100,&v);
            auto shape=std::make_unique<DColPrimSphere>(gpg::Sphere{v.GetPosition(),height},gpg::Vector3{});
            v.mSpatial->bounds=shape->Bounds();
            v.mSpatial->collision=std::move(shape);
        }
        if (which==Blocked) BuildOccupancy::Fill(reserved,{0,0,w,h},true);
    }
    void Finish() {
        auto area=u.mReservedArea;
        Check(!area.x0 && !area.x1 && !area.y0 && !area.y1);
        Check(!u.HasState(UNITSTATE_Teleporting) && !u.HasState(UNITSTATE_WaitingForTransport));
        Show(drive.command[0].mResult);
        v.mSpatial.reset();
    }
    void Inspect(Scenario which) {
        for (int x:{u.mReservedArea.x0,u.mReservedArea.y0,u.mReservedArea.x1,u.mReservedArea.y1}) Show(x);
        if (u.HasState(UNITSTATE_Teleporting)) {
            auto& q=u.GetTransform();
            for (float f:{q.position.y,q.rotation.w,q.rotation.x,q.rotation.y,q.rotation.z}) Show(Bits(f));
            if (which==Interrupted) v.mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_TransportLoading);
        }
    }
};
} // namespace simlandload

int main(int argc,char** argv) {
    Moho::UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    for (std::int16_t x:{-32768,-1,0,32767}) for (std::int16_t z:{-32768,-1,0,32767})
        simlandload::Check(Moho::SOCellPos{x,z}.IsValid()==(x!=-32768 && z!=-32768));
    Moho::CUnitCallLandTransport blank;
    simlandload::Check(!blank.mTime && !blank.mBoarded && !blank.mReserved && !blank.mCarrier.Get() &&
                        blank.mStart.rotation.w==1 && blank.mEnd.rotation.w==1);
    return simlandload::Run<simlandload::Client>(argc,argv);
}
