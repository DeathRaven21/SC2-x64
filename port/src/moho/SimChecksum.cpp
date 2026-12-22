#include "SimChecksum.h"
#include "Entity.h"
#include "RandomStream.h"
#include "Sim.h"
#include "SimConsole.h"
#include "SimulationControl.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "SimLog.h"
#include <cstddef>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
unsigned Bits(float x) {
    unsigned bits;
    std::memcpy(&bits,&x,4);
    return bits;
}

void LogDigest(Sim& sim,const char* format="      %s\n") {
    gpg::MD5Digest digest;
    sim.mSync.Final(digest.data());
    SIM_Log(sim,format,gpg::MD5Context::Hex(digest.data()).c_str());
}

void LogResources(Sim& sim,const SEconTotals& totals) {
    for (int i=0;i<3;++i) {
        SIM_Log(sim,"Resource Index: %d\n",i);
        // 0x87df83..0x87dfe3 pushes a single double for each two-value
        // format. Supply a defined zero instead of reading a second stack slot.
        SIM_Log(sim,"    mStored=%f,%f\n",double(totals.mValues[0][i]),0.);
        SIM_Log(sim,"    mIncome=%f,%f\n",double(totals.mValues[1][i]),0.);
        SIM_Log(sim,"    mReclaimed=%f,%f\n",double(totals.mValues[2][i]),0.);
        SIM_Log(sim,"    mLastUseRequested=%f,%f\n",double(totals.mValues[3][i]),0.);
        SIM_Log(sim,"    mLastUseActual=%f,%f\n",double(totals.mValues[4][i]),0.);
        SIM_Log(sim,"    mMaxStorage[%d]=%llu\n",i,totals.mTotals[i]);
    }
    LogDigest(sim);
}

void CheckArmy(Sim& sim,SimArmy& army) {
    SIM_Log(sim,"  \"%s\" [%s]\n",army.mConstant.mPlayerName.c_str(),army.mConstant.mArmyName.c_str());
    auto* economy=army.GetEconomy();
    if (!economy) throw std::logic_error("army checksum requires an economy");
    // +0x20 through +0x73, omitting any native tail padding.
    const auto& totals=economy->mTotals;
    static_assert(offsetof(SEconTotals,mValues)==24 && sizeof(SEconValue)==12);
    sim.mSync.Update(&totals,84);
    if (sim.mLogFile) LogResources(sim,totals);
    if (sim.mBeat%100==0) {
        // 0x67fa70 CAiReconDBImpl::UpdateSimChecksum returns immediately.
        SIM_Log(sim,"    CAiReconDBImpl::UpdateSimChecksum()\n");
        SIM_Log(sim,"    Research Checksum\n");
        army.SyncResearch();
    }
    if (sim.mLogFile) LogDigest(sim);
}

void CheckEntity(Sim& sim,Entity& entity) {
    auto id=entity.mConstant.mEntity.value;
    sim.mSync.Update(&id,4);
    if (sim.mLogFile) {
        SIM_Log(sim,"  0x%08x\n",id);
        LogDigest(sim);
    }
    const auto& data=entity.mVariable;
    const float health=data.mUnknown1C[0];
    sim.mSync.Update(&health,4);
    if (sim.mLogFile) {
        SIM_Log(sim,"    health: %.1f 0x%08x\n",double(health),Bits(health));
        LogDigest(sim);
    }
    auto* name=entity.GetBlueprintId();
    sim.mSync.Update(name,unsigned(std::strlen(name)+1));
    if (sim.mLogFile) {
        SIM_Log(sim,"    bp:%s\n",name);
        LogDigest(sim);
    }
    const auto& pose=data.mTransform28;
    static_assert(sizeof(pose)==28);
    sim.mSync.Update(&pose,28);
    if (sim.mLogFile) {
        float v[7];
        std::memcpy(v,&pose,sizeof v);
        SIM_Log(sim,"    pos: <%7.2f,%7.2f,%7.2f> [0x%08x 0x%08x 0x%08x]\n",
                double(v[4]),double(v[5]),double(v[6]),Bits(v[4]),Bits(v[5]),Bits(v[6]));
        SIM_Log(sim,"    rot: <%7.4f,%7.4f,%7.4f,%7.4f> [0x%08x 0x%08x 0x%08x 0x%08x]\n",
                double(v[0]),double(v[1]),double(v[2]),double(v[3]),Bits(v[0]),Bits(v[1]),Bits(v[2]),Bits(v[3]));
        LogDigest(sim);
    }
    auto velocity=entity.GetVelocity();
    sim.mSync.Update(&velocity,12);
    if (sim.mLogFile) {
        SIM_Log(sim,"   vel: <%7.2f,%7.2f,%7.2f> [0x%08x 0x%08x 0x%08x]\n",
                double(velocity.x),double(velocity.y),double(velocity.z),
                Bits(velocity.x),Bits(velocity.y),Bits(velocity.z));
        LogDigest(sim);
    }
}
} // namespace

unsigned SIM_ChecksumPeriod(Sim& sim) {
    SIM_RegisterVariables();
    auto* value=dynamic_cast<TSimConVar<int>*>(CSimConCommand::Find("sim_ChecksumPeriod"));
    if (!value) throw std::logic_error("missing sim_ChecksumPeriod");
    unsigned period=unsigned(value->Get(sim));
    if (!period) throw std::domain_error("sim_ChecksumPeriod is zero");
    return period;
}

// The slot belongs to the beat being published. A beat between checksums
// clears a previous lap of the ring without discarding accumulated data.
void SIM_PublishChecksum(Sim& sim) {                                           // 0x87b4ab..0x87b63d
    auto& digest=SIM_Control(sim).history[sim.mBeat&127];
    if (sim.mBeat%SIM_ChecksumPeriod(sim)==0) {
        sim.mSync.Final(digest.data());
        sim.mSync.Init();
    } else digest={};
    if (sim.mLogFile)
        SIM_Log(sim,"beat %d final checksum: %s\n",int(sim.mBeat),
                gpg::MD5Context::Hex(digest.data()).c_str());
}

bool SIM_ReadChecksum(const Sim& sim,unsigned beat,SimChecksum& out) {
    const auto age=sim.mBeat-beat;
    if (!age || age>128) return false;
    out=sim.mControl ? sim.mControl->history[beat&127]:SimChecksum{};
    return true;
}

void SIM_UpdateChecksum(Sim& sim) {
    SIM_Log(sim,"Sim::UpdateChecksum Start:");
    LogDigest(sim);
    SIM_Log(sim,"Armies\n");
    for (auto* army:sim.mArmies) CheckArmy(sim,*army);
    SIM_Log(sim,"Dirty Entities\n");
    for (auto* node=sim.mDirty.mNext;node!=&sim.mDirty;node=node->mNext)
        CheckEntity(sim,*static_cast<Entity::DirtyLink*>(node)->entity);
    SIM_Log(sim,"Random state:\n");
    if (!sim.mRandom) throw std::logic_error("simulation checksum requires a random stream");
    sim.mRandom->AddToDigest(sim.mSync);
    LogDigest(sim,"  %s\n");
}
} // namespace Moho
