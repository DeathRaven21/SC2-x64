#pragma once
#include "SimulationEnums.h"
#include "ScopedWeakPtr.h"
#include "STIStates.h"
#include "EntityCategory.h"
#include "gpg/Geometry.h"
#include "gpg/fastvector.h"
#include "gpg/Rect.h"
#include <memory>
#include <array>
#include <map>
#include <vector>

namespace Moho {
namespace draw { struct Box3f; }
class Unit;
class Entity;
class Sim;
class STIMap;
class CInfluenceMap;
class ReconBlip;
class CIntelGrid;
class SimArmy;
struct EntitySet;

bool VisibleToArmy(const Entity&,SimArmy*);                                   // 0x761460

// A source can expire while the army still remembers the old ID. The
// weak chain can change even when this key lives in a const map node.
// Only the saved ID determines the unsigned sort order (0x681b00).
struct SReconKey {
    mutable ScopedWeakPtr<Entity> mSource;
    EntId mId{};
    SReconKey()=default;
    SReconKey(unsigned id) : mId{id} {}
    explicit SReconKey(Entity&);
    bool operator<(const SReconKey& rhs) const { return mId.value<rhs.mId.value; }
};
using ReconBlipMap=std::multimap<SReconKey,ReconBlip*>;

class IAiReconDB {
public:
    virtual ~IAiReconDB()=default;
    virtual SimArmy* Owner() const=0;                                        // +0x58
    virtual std::shared_ptr<CIntelGrid> Grid(EIntel) const=0;                 // +0x20..0x3c
    virtual const std::vector<ReconBlip*>& Blips() const=0;                     // +0x1c
    void CollectBlips(const gpg::Vector3&,float radius,gpg::fastvector<ReconBlip*>&) const; // +0x18
    void CollectBlips(const draw::Box3f&,gpg::fastvector<ReconBlip*>&) const;  // +0x14
    virtual ReconBlip* FindBlip(Unit*) const=0;                               // +0x4c
    virtual EntitySet BlipsFor(Unit*) const=0;                                // +0x50
    virtual unsigned Visibility(gpg::Vector3,unsigned requested) const=0;      // +0x10
    virtual unsigned Visibility(gpg::Rect2i,float elevation,unsigned requested) const=0; // +0x0c
    virtual void SetFogOfWar(bool)=0;                                         // +0x40
    virtual bool FogOfWar() const=0;                                          // +0x44
    virtual void ClearArea(gpg::Rect2i)=0;                                   // +0x54
};

class CAiReconDBImpl : public IAiReconDB {
public:
    CAiReconDBImpl()=default;                                                 // 0x67cea0
    CAiReconDBImpl(SimArmy&,bool fogOfWar);                                   // 0x67cb40
    unsigned Visibility(gpg::Vector3,unsigned) const override;                // 0x67e7a0
    unsigned Visibility(gpg::Rect2i,float,unsigned) const override;            // 0x67e7f0
    ReconBlip& Acquire(Unit&,bool fake);                                      // 0x67d680
    void UpdateBlip(ReconBlip&,Unit&,unsigned flags);                        // 0x67ecc0
    void ClearBlip(ReconBlip&);                                              // 0x67f220
    inline static int sDebugArmy=-1;                                         // 0x1527610
    void Tick(unsigned ticks);                                                // 0x67d9d0
    void ClearAll();                                                         // 0x67cfe0
    void ClearArea(gpg::Rect2i) override;                                     // 0x67d240
    void RefreshIntel();                                                      // 0x67e460
    unsigned VisibilityFor(Entity*,gpg::Vector3,unsigned) const;              // 0x67e840
    unsigned VisibilityFor(Entity*,gpg::Rect2i,float,unsigned) const;          // 0x67e8f0
    const std::vector<ReconBlip*>& Blips() const override { return mOrdered; } // 0x67e500
    ReconBlip* FindBlip(Unit*) const override;                                // 0x67e510
    EntitySet BlipsFor(Unit*) const override;                                 // 0x67f0f0
    SimArmy* Owner() const override { return mArmy; }                         // 0x67d4e0
    std::shared_ptr<CIntelGrid> Grid(EIntel type) const override {             // 0x67e9c0..0x67eb10
        unsigned i=unsigned(type)-1;
        return i<mGrids.size() ? mGrids[i] : nullptr;
    }
    // The original comparison uses the unsigned entity id. The simulation
    // retains ownership of the blip and removes it before destruction.
    ReconBlipMap mBlips;
    std::vector<ReconBlip*> mOrdered;                                        // +0x10
    SimArmy* mArmy=nullptr;                                                   // +0x30
    std::array<std::shared_ptr<CIntelGrid>,8> mGrids;                        // +0x40
    std::vector<ReconBlip*> mPending;                                         // +0x20
    const STIMap* mMap=nullptr;                                               // +0x34
    Sim* mSim=nullptr;                                                        // +0x38
    CInfluenceMap* mInfluence=nullptr;                                        // +0x3c
    EntityCategory mNotVisible,mCannotBeCloaked,mCannotBeStealthed;           // +0x80, +0xa8, +0xd0
    void SetFogOfWar(bool enabled) override { if (mGrids[0]) mFogOfWar=enabled; } // 0x67d640
    bool FogOfWar() const override { return mFogOfWar && mGrids[0]; }          // 0x67d660
    bool mFogOfWar=false;                                                     // +0xf8
};
} // namespace Moho
