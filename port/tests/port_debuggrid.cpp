#include "../src/moho/DebugGrid.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/Camera.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/IntelGrid.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "blueprint_types.h"
#include "debuggrid_fixture.h"

namespace debuggrid {
using namespace Moho;
struct Native : SimArmy {
    mutable Sim sim;
    HeightMap heights;
    STIMap map{heights};
    gpg::BitArray2D masks[3];
    BuildOccupancy occupancy{map,masks[0],masks[1],nullptr,&masks[2]};
    draw::Camera camera;
    CAiReconDBImpl recon;
    Sim* GetSim() const override { return &sim; }
    CAiBrain* GetBrain() const override { std::abort(); }
    CArmyStats* GetStats() override { std::abort(); }
    template<class T> static void Describe() {
        auto* t=static_cast<RDebugOverlayClass*>(bptest::Describe<T>());
        bptest::CheckObject(t,gpg::RTYPE_Of<RDebugOverlayClass>());
        bptest::Constructors<T>();
        auto null=gpg::REF_MakeDynamic(static_cast<T*>(nullptr));
        Check(!null.mObj && null.mType==t);
        auto place=reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,void*)>(t->mFuncs[3]);
        Check(place(&null,nullptr)==&null && !null.mObj && null.mType==t);
        std::printf("%s|%s\n",t->Label(),t->Help());
    }
    static void Init() {
        RegisterGridOverlays();
        Describe<RDebugGrid>();
        Describe<RDebugRadar>();
    }
    explicit Native(const Case& c) : heights(c.width,c.height) {
        c.Terrain(heights);
        camera.scaled=c.scale;
        camera.world.planes.resize(c.count,{});
        for (unsigned j=0;j<c.count;++j) camera.world.planes.begin()[j]=c.planes[j];
        camera.world.Rebuild();
        for (unsigned i=0;i<3;++i) {
            masks[i].Resize(c.width,c.height);
            c.Mask(masks[i].mBits,masks[i].mStride,i);
        }
        for (unsigned i=0;i<8;++i) if (c.Present(i)) {
            auto& grid=recon.mGrids[i];
            grid=std::make_shared<CIntelGrid>(map,c.Step(i));
            c.Intel(i,grid->Width(),grid->Height(),[&](int x,int z)->auto& { return grid->Cell(x,z); });
        }
        mRecon=&recon;
        sim.mArmies.push_back(this);
        sim.mDebugCamera=&camera;
        sim.mMap=&map;
        sim.mOccupancy=&occupancy;
    }
    void Draw(unsigned index) {
        auto* t=index ? gpg::RTYPE_Of<RDebugRadar>() : gpg::RTYPE_Of<RDebugGrid>();
        auto ref=t->NewRef();
        auto* listener=static_cast<RDebugOverlay*>(gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<RDebugOverlay>()).mObj);
        Check(listener && listener->Empty());
        listener->BeatComplete(sim);
        ref.Delete();
        Check(sim.mPendingRequest && sim.mPendingRequest.use_count()==1);
        auto& q=*sim.mPendingRequest;
        Print(q.lines.data(),unsigned(q.lines.size()),q.quads.data(),unsigned(q.quads.size()));
        q.Clear();
        for (auto& grid:recon.mGrids) Check(!grid || grid.use_count()==1);
    }
    static void Finish() {}
};
} // namespace debuggrid
int main(int argc,char** argv) { return debuggrid::Run<debuggrid::Native>(argc,argv); }
