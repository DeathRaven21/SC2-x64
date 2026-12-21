#include "ReconArchive.h"
#include "AniPose.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "ReconBlip.h"
#include "ScmFactory.h"
#include "SimReflect.h"
#include "UnitArchive.h"
#include "gpg/RSharedPointerType.h"
#include "gpg/RVectorType.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class Archive> void Intel(Archive* a,void* p,int,RRef*) {             // 0x686000, 0x6860d0
    auto& info=*static_cast<SPerArmyReconInfo*>(p);
    if constexpr (std::is_same_v<Archive,ReadArchive>) a->ReadUInt(&info.mFlags);
    else a->WriteUInt(info.mFlags);
    Value(*a,info.mVisible);
    if (!info.mVisible) return;
    RRef mesh{},scm{},poses[2]{};
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        ReadMeshPointer(*a,info.mMesh,&mesh);
        SER_ReadShared(*a,info.mScmResource,&scm);
        for (int i=0;i<2;++i) SER_ReadShared(*a,info.mPoses[i],&poses[i]);
    } else {
        WriteMeshPointer(*a,info.mMesh,&mesh);
        SER_WriteShared(*a,info.mScmResource,&scm);
        for (int i=0;i<2;++i) SER_WriteShared(*a,info.mPoses[i],&poses[i]);
    }
    Value(*a,info.mHealth);
    Value(*a,info.mMaxHealth);
    Value(*a,info.mBuildProgress);
    Value(*a,info.mDead);
}

void SaveArgs(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* result) { // 0x67c5c0
    RRef owner{};
    WriteSim(*a,static_cast<ReconBlip*>(p)->mSim,&owner);
    result->mState=kTrackUnowned;
}

void Construct(ReadArchive* a,int,RRef*,SerConstructResult* out) {             // 0x67c770
    Sim* sim=nullptr;
    RRef owner{};
    ReadSim(*a,sim,&owner);
    if (!sim) throw std::runtime_error("ReconBlip archive requires a simulation");
    out->SetUnowned(REF_MakeDynamic(new ReconBlip(*sim)),0);
}

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {            // 0x689c80, 0x689de0
    auto& b=*static_cast<ReconBlip*>(p);
    Field<Entity>(*a,b);
    Field<WeakPtr<Unit>>(*a,b.mSource);
    Value(*a,b.mSourceMobile);
    Field(*a,b.mOffset);
    Field(*a,b.mUnitConstant);
    Field(*a,b.mUnitVariable);
    Field(*a,b.mPerArmy);
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        // Original +372 and +754..756 are aliases inside mUnitVariable.
        b.mAttachedMobile=b.mUnitVariable.mFlags68[2];
        const auto& flags=b.mUnitVariable.mAttributes;
        b.mFlags754[0]=flags.mUnknownB4;
        b.mFlags754[1]=flags.mUnknownB5;
        b.mFlags754[2]=flags.mUnknownB6;
    }
}
} // namespace

void RECON_RegisterArchive() {
    UNIT_RegisterArchive();
    static BlueprintType<SPerArmyReconInfo> type(                              // 0x67aca0
        "SPerArmyReconInfo",".?AUSPerArmyReconInfo@Moho@@",[](auto& t){ t.mVersion=1; });
    static SerSaveLoadHelper<SPerArmyReconInfo> info(Intel<ReadArchive>,Intel<WriteArchive>);
    RTYPE_RegisterVector<SPerArmyReconInfo>(                                   // 0x687880
        ".?AV?$vector@USPerArmyReconInfo@Moho@@V?$allocator@USPerArmyReconInfo@Moho@@@std@@@std@@");
    static SerSaveConstructHelper<ReconBlip> save(SaveArgs);
    static SerConstructHelper<ReconBlip> create(Construct,[](void* p){ delete static_cast<ReconBlip*>(p); });
    static SerSaveLoadHelper<ReconBlip> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
