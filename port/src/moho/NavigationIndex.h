#pragma once
#include "NavigationAgent.h"
#include "CommandGroups.h"
#include <array>
#include <vector>

namespace Moho {
// The spatial index is a broad phase. Several cells can share a bucket,
// and the caller applies distance and collision tests to its candidates.
class NavigationIndex final : public AgentIndex {
public:
    static constexpr unsigned Levels=10,Buckets=16384;
    using VisitOne=void (*)(void*,NavigationAgent&);

    NavigationIndex();                                                       // 0xb58b20
    ~NavigationIndex() override;
    NavigationIndex(const NavigationIndex&)=delete;
    NavigationIndex& operator=(const NavigationIndex&)=delete;
    static std::uint16_t Bucket(int x,int z,unsigned level);                   // 0xb58aa0
    void Attach(NavigationAgent&) override;                                            // 0xb58c90
    bool Move(NavigationAgent&,SCoordsVec2) override;                          // 0xb58d00
    void Detach(NavigationAgent&) noexcept override;                           // 0xb58e60
    void Query(NavigationAgent* skip,SCoordsVec2 center,float radius,
               unsigned mask,VisitOne,void*);                                 // 0xb58ec0
    void BeginPairs() { ++mEpoch; }                                           // 0xb423b1
    void Pairs(NavigationAgent&,VisitPair,void*) override;                    // 0xb59140
    unsigned Mask() const { return mMask; }
    unsigned Count(unsigned level) const { return mCounts.at(level); }
private:
    friend class RDebugGpNav;
    unsigned mMask=0;
    std::array<unsigned,Levels> mCounts{};
    std::vector<gpg::DListNode> mHeads;
    std::vector<std::uint16_t> mSeen;
    std::uint16_t mEpoch=0;
    gpg::DListNode mBindings;
};

class NavigationPlanner : public NavigationGroupPlanner {
public:
    void ChangeAgentLayer(NavigationAgent&,unsigned) override;                 // 0xb41a00
    static void Unregister(NavigationAgent&);                                         // 0xb41a90
    void PushAway(SCoordsVec2,float radius,float strength,unsigned mask,
                  bool falloff);                                             // 0xb41ca0, 0xb41e60
    bool InCircle(std::vector<NavigationAgent*>&,SCoordsVec2,float radius);    // 0xb41fd0
    bool InRectangle(std::vector<NavigationAgent*>&,SCoordsVec2 origin,
                     SCoordsVec2 size);                                       // 0xb421a0
    NavigationIndex& Layer(unsigned);
private:
    std::array<std::unique_ptr<NavigationIndex>,5> mLayers;
};
} // namespace Moho
