#pragma once
#include "NavigationRoute.h"
#include <vector>

namespace gpg { class Stream; }
namespace Moho {
// One distance-field calculation. A cell occupies three bytes, a little
// endian unsigned path cost followed by search flags.
struct NavigationWave {
    using U16=std::uint16_t;
    using Byte=std::uint8_t;
    struct Neighbor {
        U16 distance;
        Byte terrain;
    };
    static U16 Combine(Neighbor,Neighbor);                                    // 0xb47870
    static U16 Relax(U16 current,Neighbor north,Neighbor south,
                     Neighbor west,Neighbor east);                            // 0xb49980

    NavigationWave()=default;
    NavigationWave(const NavigationWave&)=delete;
    NavigationWave& operator=(const NavigationWave&)=delete;
    void Reset();                                                             // 0xb49f90
    bool Read(gpg::Stream&);                                                   // 0xb49dc0
    unsigned NeighborCount() const { return mNeighbors.empty() ? mSavedCount : unsigned(mNeighbors.size()); }
    void Resize(const PathGrid&);                                             // 0xb57310
    bool Unreached(SOCellPos p) const {                                       // 0xb57200
        const auto& g=mField.grid;
        auto i=std::int64_t(p.z-g.origin.z)*g.width+(p.x-g.origin.x);
        return i>=0 && std::size_t(i)<mBytes.size()/3 && Cost(unsigned(i))==0xffff;
    }
    bool SaveField(const char*) const;                                        // 0xb57d20
    bool LoadField(const char*);                                              // 0xb57db0
    bool WriteField(gpg::Stream&) const;                                      // 0xb57e40
    bool ReadField(gpg::Stream&);                                             // 0xb57f60
    bool Seed(NavigationRoute&);                                              // 0xb47a90
    U16 Cost(unsigned i) const { return U16(mBytes[i*3]|(U16(mBytes[i*3+1])<<8)); }
    Byte& Flags(unsigned i) { return mBytes[i*3+2]; }
    void SetCost(unsigned i,U16 value) {
        mBytes[i*3]=Byte(value);
        mBytes[i*3+1]=Byte(value>>8);
    }
    void Enqueue(unsigned i);                                                 // 0xb57430

    unsigned Lowest(unsigned) const;                                          // 0xb574e0
    SOCellPos Position(unsigned i) const;
    void Include(unsigned i);
    void ExpandBounds();
    bool CheckStarts(NavigationRoute&) const;                                 // 0xb49ac0
    bool ChooseAxes(const NavigationRouteState&,SOCellPos);                    // 0xb48cc0
    void SetBoundary(SOCellPos,bool,int&);
    void Focus(const NavigationRouteState&,int&);                             // 0xb48d60
    void Unfocus(const NavigationRouteState&,int&);                           // 0xb48f50
    void Trace(unsigned,SOCellPos,int);                                        // 0xb47f00
    bool Uniform(NavigationRoute&,int&);                                      // 0xb48080
    void AddPending(unsigned);
    void WeightedStep(int&);
    bool Solve(NavigationRoute&,int&);                                        // 0xb49060

    unsigned mId=0;
    U16 mThreshold=5;
    SOCellPos mLow{-1,-1},mHigh{-1,-1};
    std::vector<unsigned> mNeighbors,mPending;                                // +0x14, +0x1c
    unsigned mPendingLimit=0;
    unsigned mCursor=0,mMode=0;
    int mXStep=16,mZStep=16;
    NavigationCostField mField;                                              // +0x34
    std::vector<Byte> mBytes;                                                 // +0x40
    unsigned mFrontCount=0;                                                  // +0x44, active prefix
    std::vector<unsigned> mFront;                                             // +0x4c
    int mIteration=0,mStopAt=0,mProgress=0;
    unsigned mSavedCount=0;                                                   // +0x10, no index data in .paths
};
} // namespace Moho
