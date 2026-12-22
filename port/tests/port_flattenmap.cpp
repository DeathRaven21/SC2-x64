#include "creation_world.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/TerrainEdit.h"
#include "flattenmap_fixture.h"

namespace flattentest {
using namespace Moho;
struct Driver : SimControlActions {
    sitetest::Native scene;
    CUnitMotion motion[nUnits];
    std::unique_ptr<STIMap> map;
    Driver() { SIM_Control(scene.sim).actions=this; }
    void WarpUnit(Unit& unit,const VTransform& pose) override {
        PrintWarp(U(&unit-scene.units),pose.position);
    }
    void Start(U i,const Board& b) {
        scene.Start(i,b);
        map=std::make_unique<STIMap>(scene.world.terrain.heights);
        scene.sim.mMap=map.get();
        for (U j=0;j<nUnits;++j) {
            U f=sitetest::Flags(i,j);
            auto& unit=scene.units[j];
            unit.mVariable.mLayer=ELayer(OnLayer(f));
            unit.mUnknown1A1=Destroyed(f);
            motion[j].mUnknown90=false;
            unit.mUnitMotion=HasMotion(f) ? motion+j:nullptr;
        }
    }
    void Flatten(Rect2i r,float h) { FlattenMapRect(scene.sim,r,h); }
    void Finish() {
        std::printf(" m");
        for (auto& m:motion) std::printf("%u",U(m.mUnknown90));
        auto& s=SIM_Control(scene.sim);
        for (auto* list:{&s.mFrameRects,&s.mSavedRects}) {
            std::printf(" [");
            for (auto& r:*list) PrintRect(r);
            std::printf("]");
            list->clear();
        }
        PrintTerrain(map->Heights());
    }
};

static void Published(bool borrowed) {
    auto check=[](bool ok) { if (!ok) std::abort(); };
    constexpr auto index=3*17+2;
    std::shared_ptr<const HeightMap> retained;
    HeightMap original(16,16);
    original.Data()[index]=123;
    {
        Sim sim;
        EntityDB entities;
        CCommandDB commands{&sim};
        CResearchCmdDB research{&sim};
        SimFramePublisher publisher(sim);
        STIMap view(original),owned(16,16);
        sim.mEntities=&entities;
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        sim.mMap=borrowed ? &view:&owned;
        auto before=sim.mMap->SharedHeights();
        FlattenMapRect(sim,{2,3,2,3},3.f);
        auto frame=publisher.Publish();
        retained=frame.mHeights;
        check(retained && retained.get()==&sim.mMap->Heights());
        check(borrowed ? !before:before==retained);
        check(retained->Data()[index]==384 && frame.mRects.size()==1);
        FlattenMapRect(sim,{2,3,2,3},4.f);
        check(frame.mHeights->Data()[index]==512 && original.Data()[index]==123);
        auto next=publisher.Publish();
        check(next.mHeights==retained && next.mRects.size()==1);
        auto& s=SIM_Control(sim);
        check(s.mFrameRects.empty() && s.mSavedRects.size()==2);
    }
    check(retained->Data()[index]==512);
}
} // namespace flattentest

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    flattentest::Published(false);
    flattentest::Published(true);
    return flattentest::Run<flattentest::Driver>(argc>1 ? std::atoi(argv[1]):512);
}
