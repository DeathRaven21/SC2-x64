#pragma once
#include "IdPool.h"
#include "ScriptObject.h"
#include "gpg/DListNode.h"
#include "gpg/Geometry.h"
#include "gpg/Rect.h"
#include <array>
#include <map>
#include <set>
#include <vector>

namespace Moho {
class LuaMetatableFactory;
class Sim;
class SimArmy;

struct SDecalInfo {
    SDecalInfo()=default;                                                     // 0x8b7260
    SDecalInfo(const SDecalInfo&);                                            // 0x8b05d0
    SDecalInfo& operator=(const SDecalInfo&)=default;
    gpg::Rect2f Bounds() const;                                               // 0x8b70d0
    bool VisibleTo(const SimArmy& owner,const SimArmy& viewer) const;          // 0x8b0a80

    gpg::Vector3 mPosition{},mSize{},mRotation{};
    std::array<std::string,2> mTextures;                                     // +0x24
    bool mLimitedVisibility=false;                                             // +0x5c
    float mLodParam=0;
    unsigned mExpires=0;                                                      // +0x64, absolute tick
    std::string mType;
    unsigned mId=0,mArmy=0,mSortOrder=0;
};

class CDecalHandle final : public CScriptObject, public gpg::DListNode {
public:
    CDecalHandle();                                                           // 0x8b0370
    CDecalHandle(lua_State*,unsigned,const SDecalInfo&,int tick);              // 0x8b0400
    ~CDecalHandle() override;                                                  // 0x8b0680
    gpg::RType* GetClass() const override;                                     // 0x8b0330
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x8b0350
    static void RegisterReflection();
    static LuaMetatableFactory& Factory();                                     // 0x7561c0
    static int InstanceCount();                                               // 0x8b28c0

    SDecalInfo mInfo;                                                         // +0x3c
    unsigned mVisible=0;
    int mCreatedAt=0;
    bool mPublished=false;
    bool Visible(unsigned i) const { return mVisible&(1u<<(i&31)); }           // 0x8b0540
    void Reveal(unsigned i) { mVisible|=1u<<(i&31); }                         // 0x8b0560
};

// Each live handle belongs to the intrusive list. Expiration buckets
// reference the same handles. Native script references become invalid when
// the handle leaves the buffer, irrespective of whether it was published.
class CDecalBuffer {
public:
    CDecalBuffer()=default;                                                   // 0x8b3c10, 0x8b3cb0
    explicit CDecalBuffer(Sim& sim) : mSim(&sim) {}                           // 0x8b0bb0
    ~CDecalBuffer();                                                          // 0x8b0cb0
    CDecalBuffer(const CDecalBuffer&)=delete;
    CDecalBuffer& operator=(const CDecalBuffer&)=delete;
    CDecalHandle* Add(const SDecalInfo&);                                      // 0x8b0e10
    void Destroy(CDecalHandle*);                                               // 0x8b10d0
    void Update();                                                            // 0x8b1180
    void Exchange(std::vector<SDecalInfo>& added,std::vector<unsigned>& removed); // 0x8b16f0
    Sim* mSim=nullptr;                                                        // Borrowed, rebound by the archive
    IdPool mIds;
    gpg::DListNode mHandles;
    std::map<unsigned,std::set<CDecalHandle*>> mExpires;
    std::vector<SDecalInfo> mAdded;
    std::vector<unsigned> mRemoved;
private:
    void Remove(CDecalHandle&);
};
} // namespace Moho
