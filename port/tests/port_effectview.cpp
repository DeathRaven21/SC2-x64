#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/WorldParticles.h"
#include "../src/moho/EffectBlueprint.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimulationControl.h"
#include "effectview_fixture.h"
#include <windows.h>

namespace fxview {
using namespace Moho;
struct Recon final : CAiReconDBImpl {
    U tick=0;
    using CAiReconDBImpl::Visibility;
    unsigned Visibility(Vec p,U requested) const override { return Fog(tick,p,requested) ? 8:0; }
};

struct Native {
    Sim sim;
    Recon recon;
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    CEffectManagerImpl manager{sim};
    RTrailBlueprint bp;
    CEfxBeam beam{manager,nullptr,0};
    CEfxTrailEmitter trail{manager,{},bp,0,false};
    Native() {
        sim.mArmies={&army};
        army.mRecon=&recon;
        beam.mRefresh=false;
        bp.mEmitIfVisible=true;
        bp.mTrailLength=7;
        trail.mParameters[3]=-1;
    }
    void Tick(const Frame& d) {
        auto& state=SIM_Control(sim);
        sim.mTick=recon.tick=d.tick;
        state.mCameras.resize(d.count);
        for (U i=0;i<d.count;++i) d.CameraAt(state.mCameras[i],i);
        sim.mPreviousFocusArmy=d.focus ? 0:~0u;
        beam.mAttached=d.attached;
        beam.mParameters[20]=d.cutoff;
        beam.mBeam.separateEnd=d.separate;
        for (U j=0;j<2;++j) {
            beam.mBeam.start[j].position=d.a[j];
            beam.mBeam.end[j].position=d.b[j];
            beam.mBeam.offset[j]=d.offset[j];
        }
        beam.Update();
        Emit(beam.mVisibility.firstTick);Emit(beam.mVisibility.visible);
        trail.mAttached=d.attached;
        bp.mLODCutoff=d.cutoff;
        trail.SetParameters(0,&d.offset[0].x,3);
        Emit(trail.CanEmit());
        trail.mAttached=false;
        trail.Update();
        Emit(trail.mVisibility.firstTick);Emit(trail.mVisibility.visible);
        Emit(trail.mPending);Emit(Bits(trail.mAge));
        auto list=std::move(state.mWorldParticles);
        Emit(list!=nullptr);
        if (!list) return;
        Emit(list->beams.size());
        for (auto& b:list->beams) {
            Emit(Bits(b.start[0].position.x));
            Emit(Bits(b.end[1].position.z));
            Emit(Bits(b.offset[1].y));
            Emit(b.separateEnd);
        }
        Emit(list->trails.size());
        for (auto& t:list->trails) {
            Emit(Bits(t.position[0].x));Emit(Bits(t.startTime[0]));
        }
    }
};
} // namespace fxview

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return fxview::Cases<fxview::Native>(argc,argv);
}
