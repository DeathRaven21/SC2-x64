#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/WorldParticles.h"
#include "../src/moho/EffectBlueprint.h"
#include "../src/moho/EffectRandom.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimulationControl.h"
#include "effectparticle_fixture.h"
#include <windows.h>
#include <algorithm>
#include "../src/moho/AiReconDB.h"
#include "../src/moho/SimArmy.h"

namespace fxparticle {
using namespace Moho;
struct Native {
    Sim sim;
    struct Recon final : CAiReconDBImpl {
        U tick=0;
        using CAiReconDBImpl::Visibility;
        unsigned Visibility(Vec p,U mask) const override { return Fog(tick,p,mask) ? 8:0; }
    } recon;
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    CEffectManagerImpl manager{sim};
    HeightMap heights{Trial::width-1,Trial::width-1};
    STIMap map{heights};
    REmitterBlueprint bp;
    CEfxEmitter emitter{manager,{},&bp,-1,false};
    explicit Native(Trial& t) {
        effect_detail::RandomSource::Get().generator.Seed(t.Seed());
        std::copy_n(t.heights,Trial::width*Trial::width,heights.Data());
        sim.mMap=&map;
        sim.mArmies={&army};
        army.mRecon=&recon;
        sim.mPreviousFocusArmy=0;
        emitter.mArmy=t.Army();
        map.SetWater(t.Water(),1);
        bp.mParticleResistance=t.params[25]>0;
        if (t.Distortion()) bp.mDistortionMapTexture="distortion";
        emitter.SetParameters(0,t.params,26);
        emitter.mMatrix=t.matrix;
        emitter.Placed();
        for (unsigned j=0;j<27;++j) {
            auto& keys=emitter.mCurves[j].mKeys;
            keys.ResetStorage();
            keys.InsertRange(keys.end(),t.keys[j],t.keys[j]+t.count[j]);
        }
        if (t.k%12==0) emitter.mPending=26;
    }
    static void Particle(const SWorldParticle& p) {
        Emit(Bits(p.scale));
        for (auto d:{p.position,p.velocity,p.acceleration})
            for (auto x:{d.x,d.y,d.z}) Emit(Bits(x));
        Emit(Bits(p.startTime));Emit(Bits(p.lifetime));
        for (float x:p.parameters) Emit(Bits(x));
        for (float x:p.extra) Emit(Bits(x));
        Emit(p.first);Emit(p.second);Emit(U(p.blend));Emit(U(p.z));
        Emit(U(p.flags[0])|(U(p.flags[1])<<8));
    }
    bool Tick(const Trial& t,U j) {
        auto& state=SIM_Control(sim);
        sim.mTick=recon.tick=j;
        state.mCameras.resize(t.CameraCount(j));
        for (U i=0;i<t.CameraCount(j);++i) t.Camera(state.mCameras[i],j,i);
        if (j==8) emitter.SetParameter(18,1.125f);
        if (!j) Particle(emitter.mParticle);
        emitter.Update();
        Emit(!emitter.Empty());Emit(effect_detail::RandomSource::Get().generator.mIndex);
        Emit(Bits(emitter.Parameter(3)));Emit(Bits(emitter.Parameter(22)));
        Emit(Bits(emitter.mEmission));Emit(emitter.mPending);Emit(emitter.mCurveMask);Emit(emitter.mHistoryLimit);
        if (emitter.mPrepared) Particle(emitter.mParticle);
        auto list=std::move(state.mWorldParticles);
        Emit(list ? list->particles.size():0);
        if (list) for (auto& p:list->particles) Particle(p);
        Emit(emitter.mVisibility.firstTick);Emit(emitter.mVisibility.visible);
        Vec probe=t.WaterProbe(j);
        emitter.SnapToWaterline(probe);
        Emit(Bits(probe.y));
        return !emitter.Empty();
    }
};
} // namespace fxparticle

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return fxparticle::Cases<fxparticle::Native>(argc,argv);
}
