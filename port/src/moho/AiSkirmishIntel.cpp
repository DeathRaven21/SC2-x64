#include "AiSkirmishIntel.h"
#include "AiSkirmishStrategicManager.h"
#include "AiReconDB.h"
#include "CAiBrain.h"
#include "Economy.h"
#include "Sim.h"
#include "SimArmy.h"
#include "BlueprintType.h"
#include "MathReflect.h"
#include "gpg/Archive.h"

namespace Moho {
using namespace gpg;

void AiSkirmishIntelData::Update(CAiBrain& brain) {
    if (!brain.mSim || !brain.mArmy || !brain.mArmy->GetRecon())
        throw std::logic_error("missing skirmish reconnaissance");
    auto& recon=*brain.mArmy->GetRecon();
    if (recon.Visibility(mPosition,RECON_Radar)) mRadar=unsigned(brain.mSim->mTick);
    if (recon.Visibility(mPosition,RECON_Sonar)) mSonar=unsigned(brain.mSim->mTick);
    if (recon.Visibility(mPosition,RECON_LOSNow)) mLOS=unsigned(brain.mSim->mTick);
}

bool AiSkirmishStrategicManager::NeedScouting(unsigned threshold) const {
    if (!mBrain->mSim) throw std::logic_error("missing skirmish simulation");
    unsigned tick=unsigned(mBrain->mSim->mTick);
    for (const auto& p:mScoutPoints) {
        if (!p.mRadar || tick-p.mRadar>=threshold || !p.mLOS || tick-p.mLOS>=threshold)
            return true;
    }
    return false;
}

namespace {
void ReadIntel(ReadArchive* a,void* p,int,RRef*) {                            // 0x95f490, 0x96f1d0
    auto& data=*static_cast<AiSkirmishIntelData*>(p);
    a->ReadUInt(&data.mRadar);
    a->ReadUInt(&data.mSonar);
    a->ReadUInt(&data.mLOS);
    RRef owner{};
    a->Read(RTYPE_Of<Vector3>(),&data.mPosition,&owner);
}
void WriteIntel(WriteArchive* a,void* p,int,RRef*) {                          // 0x95f4a0, 0x96f240
    auto& data=*static_cast<AiSkirmishIntelData*>(p);
    a->WriteUInt(data.mRadar);
    a->WriteUInt(data.mSonar);
    a->WriteUInt(data.mLOS);
    RRef owner{};
    a->Write(RTYPE_Of<Vector3>(),&data.mPosition,&owner);
}
} // namespace

void SKIRMISH_RegisterIntel() {
    MATH_RegisterReflection();
    static BlueprintType<AiSkirmishIntelData> type("AiSkirmishIntelData",".?AUAiSkirmishIntelData@Moho@@",nullptr);
    static SerSaveLoadHelper<AiSkirmishIntelData> serializer(ReadIntel,WriteIntel);
}
} // namespace Moho
