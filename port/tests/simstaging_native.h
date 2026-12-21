#pragma once
#include "simload_native.h"
#include "simstaging_fixture.h"
#include "../src/moho/CommandCallAirStaging.h"

namespace staging {
using namespace Moho;
struct Platform : World {
    using World::World;
    struct Match : Rules {
        EntityCategory platform;
        bool carrier=false,transportation=false;
        const EntityCategory& LookupCategory(const char* name) const override {
            return (!std::strcmp(name,"AIRSTAGINGPLATFORM") ||
                    (transportation && !std::strcmp(name,"TRANSPORTATION")) ||
                    (carrier && !std::strcmp(name,"CARRIER"))) ? platform:empty;
        }
    } match;
    RUnitBlueprint pad{"pad",&match};
    CUnitCommand later;
    Unit& guest=drive.game.u[2];
    bool queued=false;
    void Configure(bool carrier) {
        s.mRules=&match;
        drive.bp.mBlueprintOrdinal=0;
        drive.bp.mTransport.mAirClass=true;
        pad.mBlueprintOrdinal=1;
        pad.mFootprint=drive.bp.mFootprint;
        pad.mPhysics.mMaxSpeed=3;
        pad.mTransport.mStorageSlots=4;
        v.mConstant.mBlueprint=&pad;
        match.carrier=carrier;
    }
    void Install() {
        match.platform.mSet.Add(1);
        p=std::make_unique<CAiTransportImpl>(v);
        v.mTransport=p.get();
        Check(p->mStaging);
    }
};
} // namespace staging
