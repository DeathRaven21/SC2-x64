#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/EntitySet.h"
#include "../src/moho/SimulationEnums.h"
#include "../src/moho/UnitCommand.h"

namespace stocktransport {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

inline int Front(Unit& unit) {
    auto* command=unit.mCommandQueue ? unit.mCommandQueue->Front():nullptr;
    return command ? int(command->mVariable.mType):-1;
}

inline float DistanceSquared(gpg::Vector3 a,gpg::Vector3 b) {
    return (a.x-b.x)*(a.x-b.x)+(a.z-b.z)*(a.z-b.z);
}

inline void Trip(Sim& sim,freshproduction::LocalClient& client) {
    auto& rider=stockskirmish::Actor(sim,1);
    auto start=rider.GetPosition();
    auto* L=sim.mLua;
    Require(rider.Table().Push(),"missing engineer script");
    lua_setglobal(L,"transportPassenger");
    char order[256];
    std::snprintf(order,sizeof order,
        "transportCarrier=assert(CreateUnit('uua0901',1,%.9g,0,%.9g))",start.x-6,start.z+2);
    Script(L,order);
    lua_getglobal(L,"transportCarrier");
    auto* plane=Unit::Require(L,-1);
    lua_pop(L,1);
    Require(plane && plane->mTransport && plane->GetUnitBlueprint() &&
            plane->GetUnitBlueprint()->mBlueprintId=="uua0901","transport creation");
    auto& controller=*plane->mTransport;
    for (int i=0;i<10;++i) client.Advance();
    Script(L,R"lua(
        assert(table.getn(transportCarrier.EngineManipulators)==8)
        for _,m in transportCarrier.EngineManipulators do
            assert(getmetatable(m)==moho.ThrustManipulator)
        end
    )lua");
    const int slots=controller.FreeSlots();
    Require(slots==15,"transport capacity");
    // Specific unloading adds the passenger to the command. Ordinary unloading only orders the carrier.
    for (bool specific:{true,false}) {
        Require(Front(rider)==-1 && Front(*plane)==-1 && controller.CanLoadUnit(&rider),
                "transport is not ready for pickup");
        Script(L,"IssueTransportLoad({transportPassenger},transportCarrier)");
        Require(Front(*plane)==UNITCOMMAND_TransportLoadUnits && Front(rider)==Front(*plane),
                "load order did not reach both command queues");
        client.Advance();
        Require(controller.FreeSlots()==slots-1 && !rider.mParent.Get(),"missing pickup reservation");
        for (int i=0;i<100 && !rider.mParent.Get();++i) client.Advance();
        const auto pickup=sim.mTick;
        auto from=plane->GetPosition();
        {
            auto cargo=controller.GetCargo(false);
            Require(cargo.mMembers.size()==1 && cargo.mMembers[0]==&rider &&
                    controller.FreeSlots()==slots-1,"wrong passenger or slot count");
        }
        Require(rider.mParent.Get()==plane && rider.mUnit77C.Get()==plane &&
                rider.mVariable.mLayer==LAYER_Air && rider.mUnknown1D8==COLLISIONTEST_None,
                "passenger was not attached and stored");
        gpg::Vector3 target=start;
        target.x+=specific ? 12.f:-4.f;
        target.z+=specific ? 4.f:-3.f;
        target.y=sim.mMap->TerrainSample(target.x,target.z);
        std::snprintf(order,sizeof order,specific ?
            "IssueTransportUnloadSpecific({transportCarrier},categories.ENGINEER,{%.9g,%.9g,%.9g})":
            "IssueTransportUnload({transportCarrier},{%.9g,%.9g,%.9g})",target.x,target.y,target.z);
        Script(L,order);
        Require(Front(*plane)==(specific ? UNITCOMMAND_TransportUnloadSpecificUnits:UNITCOMMAND_TransportUnloadUnits)
                && Front(rider)==(specific ? Front(*plane):-1),"wrong unload command");
        bool carried=false;
        for (int i=0;i<150;++i) {
            client.Advance();
            if (rider.mParent.Get()==plane && DistanceSquared(from,plane->GetPosition())>25) {
                carried=true;
                Require(rider.mVariable.mLayer==LAYER_Air &&
                        DistanceSquared(rider.GetPosition(),plane->GetPosition())<1,"passenger lost in flight");
            }
            if (!rider.mParent.Get() && !rider.mUnit77C.Get() && Front(*plane)==-1 && Front(rider)==-1) break;
        }
        Require(carried && !rider.mParent.Get() && !rider.mUnit77C.Get() &&
                Front(rider)==-1 && Front(*plane)==-1,"transport trip did not complete");
        Require(controller.GetCargo(false).mMembers.empty() && controller.FreeSlots()==slots,
                "unload leaked cargo or a slot");
        auto at=rider.GetPosition();
        Require(!rider.IsDead() && !plane->IsDead() && rider.mVariable.mLayer==LAYER_Land &&
                rider.mUnknown1D8==COLLISIONTEST_Unit && DistanceSquared(at,target)<9 &&
                std::fabs(at.y-sim.mMap->TerrainSample(at.x,at.z))<.1f,"invalid passenger drop");
        std::printf("transport %s pickup %d idle %d drop %.3f %.3f %.3f slots %d\n",
                    specific ? "selected":"all",int(pickup),int(sim.mTick),at.x,at.y,at.z,controller.FreeSlots());
    }
    Script(L,"transportPassenger=nil transportCarrier=nil");
}
} // namespace stocktransport
