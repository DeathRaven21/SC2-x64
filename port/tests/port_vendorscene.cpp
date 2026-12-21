#include "vendorscene_fixture.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandInteract.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntityFrameVector.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/VendorBlueprint.h"
#include <cstring>

namespace vendorscene {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native {
    Sim sim;
    EntityDB entities;
    CCommandDB commands{&sim};
    CResearchCmdDB research{&sim};
    SimFramePublisher frames{sim};
    CommandTaskActions actions;
    Spec spec;
    RUnitBlueprint bp{"store",&spec};
    RVendorBlueprint catalog{"vendor",&spec};
    Unit unit{&sim};
    UnitVendor vendor{&unit,&catalog};
    CommandUnits users;
    std::vector<STISceneRequest>& v=sim.mSceneRequests;
    Native() {
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        sim.mEntities=&entities;
        sim.mCommandActions=&actions;
        unit.mConstant.mBlueprint=&bp;
        bp.mVendor.mAutoVend=false;
        bp.mVendor.mKillWhenUsed=true;
    }
    static void Print(const STISceneRequest& r) {
        Show(r.mKind,r.mName.Data(),r.mFlag,r.mArgument.Data());
    }
    void Open(const Trial& t) {
        Check(!v.capacity() && !sim.mUnitUpgrades.capacity());
        v.reserve(t.Reserve());
        catalog.mBlueprintId=t.id;
        for (U i=0;i<t.Uses();++i) {
            Check(!vendor.Use(users));
            Check(v.size()==2*(i+1));
        }
        catalog.mBlueprintId="changed";
        for (int j=0;j<2;++j) {
            alignas(STISceneRequest) unsigned char bytes[sizeof(STISceneRequest)];
            auto* r=new(bytes) STISceneRequest(v.front());
            Check(r->mName.Data()!=v.front().mName.Data());
            Check(!r->mArgument.Data() || r->mArgument.Data()!=v.front().mArgument.Data());
            Print(*r);
            r->~STISceneRequest();
        }
    }
    void Duplicate(U at,U source) {
        auto it=InsertFrameRecords(v,at,1,v[source]);
        Check(it==v.begin()+at);
    }
    void Publish(const Trial& t) {
        sim.QueueUnitUpgrade({t.i},{~t.i});
        auto frame=frames.Publish();
        Check(!v.capacity() && !sim.mUnitUpgrades.capacity() && frame.mUnitUpgrades.size()==1);
        auto& ids=frame.mUnitUpgrades.front();
        std::printf(" %u/%u %u",ids.first.value,ids.second.value,U(frame.mSceneRequests.capacity()));
        for (auto& r:frame.mSceneRequests) Print(r);
    }
    static void Finish() {
        std::vector<STISceneRequest> records(1);
        try { InsertFrameRecords(records,0,0xfffffffu,records.front()); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long") && records.size()==1);
            return;
        }
        std::abort();
    }
};
} // namespace vendorscene
int main(int argc,char** argv) { return vendorscene::Run<vendorscene::Native>(argc,argv); }
