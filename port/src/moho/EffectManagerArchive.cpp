#include "EffectManagerArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "RuntimeEffect.h"
#include "Sim.h"
#include "SimReflect.h"

namespace Moho {
using namespace gpg;

struct EffectManagerSerializer {
    static void SaveOwner(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* out) { // 0x74e980
        auto& manager=*static_cast<CEffectManagerImpl*>(p);
        RRef owner{};
        WriteSim(*a,manager.mSim,&owner);
        out->mState=kTrackUnowned;
    }

    static void Construct(ReadArchive* a,int,RRef*,SerConstructResult* out) {    // 0x74eb00
        RRef owner{};
        Sim* sim=nullptr;
        ReadSim(*a,sim,&owner);
        out->SetUnowned(REF_MakeDynamic(new CEffectManagerImpl(sim)),0);
    }
    static void Delete(void* p) {                                               // 0x74f250
        delete static_cast<CEffectManagerImpl*>(p);
    }

    static void Save(WriteArchive* a,void* p,int,RRef*) {                       // 0x74eba0, 0x74ec40
        // An expired effect may still be alive until Collect. Only the
        // active ring is serialized. A null pointer ends the sequence.
        auto& ring=static_cast<CEffectManagerImpl*>(p)->mActive;
        for (auto* link=ring.mNext;link!=&ring;link=link->mNext) {
            IEffect* effect=static_cast<CEffectInstance*>(link);
            RRef owner{};
            a->WritePointer(REF_MakeDynamic(effect),kTrackOwned,&owner);
        }
        RRef owner{};
        a->WritePointer({},kTrackOwned,&owner);
    }
    static void Load(ReadArchive* a,void* p,int,RRef*) {                        // 0x74eb90, 0x74ecc0
        auto& ring=static_cast<CEffectManagerImpl*>(p)->mActive;
        for (;;) {
            std::unique_ptr<IEffect> item;
            archive_fields::TransferOwned(*a,item);
            if (!item) return;
            auto& effect=dynamic_cast<CEffectInstance&>(*item);
            effect.MoveToTailOf(&ring);
            item.release();
        }
    }
};

void EFFECT_RegisterManagerArchive() {
    SIM_RegisterReflection();
    RegisterRuntimeEffects();
    RPointerType<IEffect>::Get();
    static BlueprintType<IEffectManager> base("IEffectManager",".?AVIEffectManager@Moho@@",nullptr);
    static BlueprintType<CEffectManagerImpl> type("CEffectManagerImpl",".?AVCEffectManagerImpl@Moho@@",
        [](auto& t){ t.template Base<IEffectManager>(); });
    using F=EffectManagerSerializer;
    static SerSaveConstructHelper<CEffectManagerImpl> writer(F::SaveOwner);
    static SerConstructHelper<CEffectManagerImpl> reader(F::Construct,F::Delete);
    static SerSaveLoadHelper<CEffectManagerImpl> fields(F::Load,F::Save);
}
} // namespace Moho
