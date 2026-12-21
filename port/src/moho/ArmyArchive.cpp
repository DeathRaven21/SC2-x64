#include "ArmyImpl.h"
#include "AiReconDB.h"
#include "ArchiveFields.h"
#include "ArmyResearchArchive.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "AiBrainArchive.h"
#include "InfluenceMap.h"
#include "PlatoonArchive.h"
#include "ReconArchive.h"
#include "ResearchTask.h"
#include "ResearchTaskArchive.h"
#include "SimEconomy.h"
#include "SimEconomyArchive.h"
#include "SimReflect.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
using namespace gpg;
using namespace archive_fields;

struct CArmyImpl::Archive {
    static void Platoons(WriteArchive& a,CArmyImpl& army) {                  // 0x810840
        for (auto* p:army.mPlatoons) {
            if (!p) throw std::logic_error("null platoon before archive terminator");
            RRef owner{};
            a.WritePointer(REF_MakeDynamic(p),kTrackOwned,&owner);
        }
        TransferUnowned<CPlatoon>(a,nullptr);
    }

    static void Platoons(ReadArchive& a,CArmyImpl& army) {                   // 0x810750
        for (;;) {
            RRef owner{};
            auto* info=a.ReadPointer(&owner);
            if (!info->mObj) return;
            auto* p=static_cast<CPlatoon*>(REF_UpcastStatic(
                {info->mObj,info->mType},RTYPE_Of<CPlatoon>()).mObj);
            if (!p || info->mState!=kTrackUnowned)
                throw std::runtime_error("invalid platoon owner in army archive");
            army.mPlatoonOwners.emplace_back(p);
            info->mState=kTrackOwned;
            army.mPlatoons.push_back(p);
        }
    }

    template<class A> static void Transfer(A* a,void* object,int,RRef*) {    // 0x81a760, 0x81aa80
        auto& army=*static_cast<CArmyImpl*>(object);
        constexpr bool reading=std::is_same_v<A,ReadArchive>;
        Field(*a,static_cast<SimArmy&>(army));
        RRef owner{};
        if constexpr (reading) ReadSim(*a,army.mSim,&owner);
        else WriteSim(*a,army.mSim,&owner);
        TransferOwned(*a,army.mBrain);
        TransferOwned(*a,army.mReconOwner);
        if constexpr (reading) army.mRecon=army.mReconOwner.get();
        TransferOwned(*a,army.mEconomy);
        if constexpr (reading) a->ReadString(&army.mCreateArgument);
        else a->WriteString(army.mCreateArgument);
        TransferOwned(*a,army.mStats);
        TransferOwned(*a,army.mInfluenceOwner);
        if constexpr (reading) army.mInfluenceMap=army.mInfluenceOwner.get();
        TransferOwned(*a,army.mQueueOwner);
        if constexpr (reading) army.mResearchQueue=army.mQueueOwner.get();
        TransferOwned(*a,army.mDispatchOwner);
        if constexpr (reading) army.mResearchDispatch=army.mDispatchOwner.get();

        Field(*a,army.mResearch);
        Field(*a,army.mResearchSync);
        Field(*a,army.mUnitSets);
        if constexpr (reading) {
            a->ReadUInt(&army.mFirstUnitOrdinal);
            a->ReadUInt(&army.mLastUnitOrdinal);
        } else {
            a->WriteUInt(army.mFirstUnitOrdinal);
            a->WriteUInt(army.mLastUnitOrdinal);
        }
        Value(*a,army.mUnitCap);
        Value(*a,army.mIgnoreUnitCap);
        Value(*a,army.mPathLand);
        Value(*a,army.mPathSea);
        Value(*a,army.mPathBoth);
        Platoons(*a,army);
        if constexpr (reading) {
            // Unit ownership may already have been loaded through the entity
            // database. Restore membership without notifying the brain twice.
            for (auto& set:army.mUnitSets) for (auto* e:set.mMembers)
                if (auto* u=e ? e->AsUnit():nullptr) army.RestoreUnitLinks(*u);
        }
    }
};

void CArmyImpl::RegisterArchive() {
    RegisterReflection();
    SIM_RegisterReflection();
    BRAIN_RegisterArchive();
    RECON_RegisterDBArchive();
    ECON_RegisterSimArchive();
    ARMY_STATS_RegisterReflection();
    INFLUENCE_RegisterArchive();
    RESEARCH_RegisterArmyArchive();
    RESEARCH_RegisterTaskArchive();
    ENTITYSET_RegisterReflection();
    PLATOON_RegisterArchive();
    static SerSaveLoadHelper<CArmyImpl> archive(
        Archive::Transfer<ReadArchive>,Archive::Transfer<WriteArchive>);
}
} // namespace Moho
