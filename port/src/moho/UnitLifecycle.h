#pragma once
#include "gpg/fastvector.h"
#include "UnitRecords.h"
#include "PrefetchSet.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Moho {
class Unit;
class ReconBlip;
struct UnitAnimationState;
class CIntel;
struct UnitVendor;
class CUnitCommandQueue;
class CUnitMotion;
class CUnitCommandIL;
class IAiCommandDispatch;
class IAiCommandILDispatch;
class IAiAttacker;
class IAiNavigator;
class IAiBuilder;
class IAiSiloBuild;
class IAiTransport;
class CEconomyEvent;

// Per-unit component ownership and placement state. A scriptless Unit has
// no occupancy or path stamp until placement is explicitly requested.
struct UnitLifecycle {
    UnitLifecycle();
    ~UnitLifecycle();
    static void ReleaseComponents(Unit& unit,UnitLifecycle* state,bool final);

    bool mFootprintMarked=false;                                              // +0x9ab
    bool mObstacleInstalled=false;                                             // +0x9ac bit 0

    // Retained across death until replacement on resurrection.
    std::unique_ptr<CUnitMotion> mUnitMotion;

    // Dispatchers listen to the queues, so their lifetime ends first.
    std::unique_ptr<CUnitCommandQueue> mCommandQueue,mAlternateQueue;
    std::unique_ptr<CUnitCommandIL> mCommandIL;
    std::unique_ptr<IAiSiloBuild> mSiloBuild;
    std::unique_ptr<IAiBuilder> mBuilder;
    std::unique_ptr<IAiNavigator> mNavigator;
    std::unique_ptr<IAiTransport> mTransport;
    std::unique_ptr<IAiAttacker> mAttacker;
    std::unique_ptr<IAiCommandDispatch> mAlternateDispatch,mDispatch;
    std::unique_ptr<IAiCommandILDispatch> mDispatchIL;

    std::map<std::string,float> mArmor;                                        // +0x86c
    bool mCounted=false,mIndexed=false,mInfluence=false,mPlatform=false;
    bool mEngineer=false,mNaval=false,mGridBasedMotion=false;                    // +0x9ad, +0x9ae, +0x9b0
    std::unique_ptr<CIntel> mIntel;
    std::unique_ptr<UnitVendor> mVendor;
    std::unique_ptr<UnitAnimationState> mAnimation;

    // +0x990, borrowed until the blip is removed from the recon database.
    gpg::fastvector_n<ReconBlip*,2> mReconBlips;
    UnitCacheFields mInfoCache;

    // Lua-created and restored events have a single owner. mEconomyEvents on
    // the Unit is the ordered weak view, also used for host-owned events.
    std::vector<std::unique_ptr<CEconomyEvent>> mOwnedEvents;                  // +0x878
    int mUnknown820=1;
    bool mUnknown9AA=false;
    CPrefetchSet mMeshes;                                                      // +0x748
};
} // namespace Moho
