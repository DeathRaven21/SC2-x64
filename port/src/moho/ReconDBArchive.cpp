#include "ReconArchive.h"
#include "AiReconDB.h"
#include "ArchiveFields.h"
#include "InfluenceMap.h"
#include "IntelHandleArchive.h"
#include "SimArmyReflect.h"
#include "SimReflect.h"
#include "gpg/RSharedPointerType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class Archive> void Transfer(Archive* a,void* p,int version,RRef*) { // 0x689fe0, 0x68a250
    auto& db=*static_cast<CAiReconDBImpl*>(p);
    Field(*a,db.mBlips);
    Field(*a,db.mOrdered);
    Field(*a,db.mPending);
    RRef army{},sim{};
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    if constexpr (reading) ReadSimArmy(*a,db.mArmy,&army);
    else WriteSimArmy(*a,db.mArmy,&army);
    auto* map=const_cast<STIMap*>(db.mMap);
    TransferUnowned(*a,map);
    if constexpr (reading) {
        db.mMap=map;
        ReadSim(*a,db.mSim,&sim);
    } else WriteSim(*a,db.mSim,&sim);
    // The army owns this map. A database reference can precede its owner.
    TransferUnowned(*a,db.mInfluence);
    for (auto& grid:db.mGrids) {
        RRef owner{};
        if constexpr (reading) SER_ReadShared(*a,grid,&owner);
        else SER_WriteShared(*a,grid,&owner);
    }
    Value(*a,db.mFogOfWar);
    Field(*a,db.mNotVisible);
    if (version>0) {
        Field(*a,db.mCannotBeCloaked);
        Field(*a,db.mCannotBeStealthed);
    }
}
} // namespace

void RECON_RegisterDBArchive() {
    RECON_RegisterKeys();
    RECON_RegisterTypes();
    ARMY_RegisterSim();
    INFLUENCE_RegisterArchive();
    ENTITYCATEGORY_RegisterReflection();
    static SerSaveLoadHelper<CAiReconDBImpl> fields(Transfer<ReadArchive>,Transfer<WriteArchive>);
}
} // namespace Moho
