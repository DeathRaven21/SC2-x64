#include "recon_events_native.h"
#include "recon_scan.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/Console.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/SimSpatialLua.h"
#include "gpg/Log.h"

namespace scans {
using namespace Moho;
struct Target : gpg::LogTarget {
    void OnMessage(int category,const std::string& msg,const std::vector<std::string>&,int) override {
        if (category==1 && msg.compare(0,8,"BlipMap:")==0) std::printf(" [%s]",msg.c_str());
    }
};
struct NativeScan : Events {
    LuaInitGroups groups;
    SimSpatialLuaBindings forms{groups,&sim};
    CIntel intel;
    std::vector<std::unique_ptr<Unit>> extra;
    explicit NativeScan(Case c) : Events(c) {
        groups.sim.Apply(vm.Get());
        const Step s{c.i,0};
        auto& viewer=armies[0];
        recon[1]=CAiReconDBImpl(armies[1],false);
        armies[1].mRecon=recon+1;
        viewer.mConstant.mArmyName="ARMY_1";
        viewer.mConstant.mPlayerName="observer";
        if (s.Omit()) recon[0].mNotVisible.mSet.Add(0);
        if (s.Own()) unit.mArmy=&viewer;
        unit.mSpatial->intel=&intel;
        bp.mPhysics.mSkirtOffsetX=-.25f;
        bp.mPhysics.mSkirtSizeX=2.5f;
        unit.mConstant.mEntity=db.Allocate(0x100000);
        db.Bind(unit.GetId(),unit);
        for (U j=0;j<s.Extra();++j) {
            auto& other=*extra.emplace_back(std::make_unique<Unit>());
            other.mSim=&sim;other.mArmy=armies+1;
            other.mConstant.mBlueprint=&bp;
            other.mUnitMotion=(j&1) ? &motion:nullptr;
            other.mVariable.mLayer=LAYER_Land;
            other.mVariable.mTransform28.position=other.mPendingCoords.position={float(2+3*j),0,9};
            other.mConstant.mEntity=db.Allocate(0x100000);
            db.Bind(other.GetId(),other);
        }
        CAiReconDBImpl::sDebugArmy=s.Debug() ? 0:-1;
    }
    void Advance(Step s) {
        auto& view=recon[0];
        if (s.Allied()) armies[1].mVariable.mSets[ALLIANCE_Ally].Add(0);
        unit.mUnknown1A1=s.Destroyed();
        for (U j=0;j<extra.size();++j) extra[j]->mUnknown1A1=s.phase>=4+(j*3)%4;
        intel.mFlags[0]={s.Jammer(),s.Enabled()};
        bp.mIntel.mJammerBlips=static_cast<unsigned char>(s.Count());
        for (U j=0;j<8;++j) {
            auto& grid=view.mGrids[j];
            if (!grid) continue;
            for (int z=0;z<grid->Height();++z)
                for (int x=0;x<grid->Width();++x)
                    grid->Cell(x,z)=std::int8_t(s.Cell(j,unsigned(z*grid->Width()+x)));
            if (!s.phase) grid->DelayRemoval({12,0,19},4,.45f);
        }
        view.Tick(s.elapsed);
    }
    void ClearAll() {
        auto* command=CSimConCommand::Find("ReconFlush");
        Check(command && !command->mUnrestricted && !command->AsVariable());
        // Put the populated database last to check the complete army loop.
        std::swap(sim.mArmies[0],sim.mArmies[1]);
        command->Execute(sim,{"ReconFlush"},{});
        std::swap(sim.mArmies[0],sim.mArmies[1]);
    }
    void Erase(bool partial) {
        Check(!vm.Run(Flush(partial),"@flush"));
    }
    void ShowList() {
        auto& view=recon[0];
        Print(U(view.mBlips.size()));Print(U(view.mPending.size()));Print(U(view.Blips().size()));
        Print(U(influence->mLocations.size()));Print(U(sim.mDestroyed.size()));
        Print(U(view.mGrids[2]->Delayed().size()));
        for (auto* b:view.Blips()) {
            const auto& info=b->mPerArmy[0];
            Print(b->mConstant.mEntity.value);Print(info.mFlags);Print(info.mVisible);
            Print(info.mDead);Print(b->IsFake());Print(b->mAttachedMobile);
            Check(b->mAttachedMobile==b->mUnitVariable.mFlags68[2]);
            Print(b->mUnitVariable.mFlags68[10]);
        }
    }
    ~NativeScan() {
        unit.mSpatial->intel=nullptr;
        spawn.reset();
        armies[1].mRecon=nullptr;
        for (auto& other:extra) {
            db.Release(other->GetId());
            other->mUnitMotion=nullptr;
        }
        db.Release(unit.GetId());
    }
};
} // namespace scans

int main(int argc,char** argv) {
    auto& console=Moho::Console::Get();
    auto* command=console.Find("recon_debug");
    if (!command || Moho::CAiReconDBImpl::sDebugArmy!=-1) return 2;
    std::printf("%s %s\n",command->Name(),command->Help());
    Moho::SIM_RegisterVariables();
    scans::Target log;
    auto* logger=gpg::GetLogBuffer();
    logger->AddTarget(&log);
    int rc=scans::Run<scans::NativeScan>(argc>1?std::atoi(argv[1]):256);
    logger->RemoveTarget(&log);
    return rc;
}
