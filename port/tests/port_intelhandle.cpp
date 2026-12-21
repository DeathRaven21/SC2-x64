#include "intelhandle_fixture.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Sim.h"
#include "../src/moho/UnitBlueprint.h"

namespace intelhandle {
using namespace Moho;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    Sim sim;
    STIMap map{width,height};
    std::shared_ptr<CIntelGrid> grid[gridCount];
    Army armies[3];
    CAiReconDBImpl db[3];
    std::unique_ptr<CIntel> intel;
    Native(const Input& a) {
        for (U j=0;j<gridCount;++j) grid[j]=std::make_shared<CIntelGrid>(map,1+j%3);
        for (U i=0;i<3;++i) {
            sim.mArmies.push_back(armies+i);
            armies[i].mRecon=&db[i];
            if (a.allies>>i&1) armies[0].mVariable.mSets[ALLIANCE_Ally].Add(i);
            db[i].mArmy=armies+i;
            for (U j=0;j<8;++j) db[i].mGrids[j]=grid[GridIndex(i,j)];
        }
        if (a.empty) intel=std::make_unique<CIntel>();
        else {
            RUnitBlueprintIntel b;
            b.mVisionRadius=a.radii[1]; b.mWaterVisionRadius=a.radii[2];
            b.mRadarRadius=a.radii[3]; b.mSonarRadius=a.radii[4]; b.mOmniRadius=a.radii[5];
            b.mRadarStealthFieldRadius=a.radii[6]; b.mSonarStealthFieldRadius=a.radii[7];
            b.mCloakFieldRadius=a.radii[8];
            b.mRadarStealth=a.flags&1; b.mSonarStealth=a.flags&2; b.mCloak=a.flags&4;
            b.mJammerBlips=a.flags&8; b.mJamRadius.mMax=a.flags&16;
            b.mSpoofRadius.mMax=a.flags&32;
            intel=std::make_unique<CIntel>(sim,db[0],b);
        }
    }
    void Add() { intel->Add(); }
    void Enable(U j) { intel->Enable(EIntel(j)); }
    void Disable(U j) { intel->Disable(EIntel(j)); }
    void Available(U j,bool b) { intel->SetAvailable(EIntel(j),b); }
    void SetRadius(U j,U radius) { intel->SetRadius(EIntel(j),radius); }
    void Delay(U j,float delay) { intel->SetDelay(EIntel(j),delay); }
    void Move(Vec p,U tick) { intel->Move(p,int(tick)); }
    void Place(Vec p,U tick) { intel->Place(p,int(tick)); }
    void Advance(U ticks) { for (auto& g:grid) g->Advance(int(ticks)); }
    void Create(U j,U radius) { intel->Create(sim,db[0],EIntel(j),radius); }
    void Destroy() { intel.reset(); }
    void Handle(Vec p,U tick) {
        for (auto& a:intel->mSensors) if (a) {
            a->Disable();
            a->Add();
            a->mDelay=0.375f;
            a->Place({},int(tick));
            a->Enable();
            a->Place(p,int(tick+1));
            a->Set(a->mCenter,11);
        }
    }
    void Trace() const {
        for (U j=0;j<14;++j) {
            auto t=EIntel(j);
            Write(U(intel->Enabled(t)));
            Write(intel->Radius(t));
            Write(intel->Delay(t));
            if (j<9) {
                auto& a=intel->mSensors[j];
                Write(U(bool(a)));
                if (a) { Write(a->mCenter); Write(a->mTick); }
            } else {
                auto b=intel->mFlags[j-9];
                Write(U(b.available));Write(U(b.enabled));
            }
        }
    }
    void Grids() const {
        for (auto& g:grid) Write(U(g.use_count()));
        for (auto& g:grid) {
            auto& cells=g->Cells();
            Write(cells.data(),U(cells.size()));
            auto& delayed=g->Delayed();
            Write(U(delayed.size()));
            for (auto& p:delayed) Write(p);
        }
    }
};
} // namespace intelhandle
int main(int argc,char** argv) { return intelhandle::Run<intelhandle::Native>(argc,argv); }
