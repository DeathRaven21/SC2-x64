#pragma once
#include "SimulationEnums.h"
#include "STIStates.h"
#include "gpg/Geometry.h"
#include "gpg/Rect.h"
#include <array>
#include <cstdint>
#include <map>
#include <vector>

namespace Moho {
class Sim;
class SimArmy;
class RUnitBlueprint;

struct InfluenceMapEntry {
    EntId mId{0xf0000000u};
    SimArmy* mArmy=nullptr;                                                   // +0x04
    gpg::Vector3 mPosition{};
    RUnitBlueprint* mBlueprint=nullptr;                                       // +0x14
    ELayer mLayer=LAYER_None;
    bool mIdentified=false;
    float mScale=1.f;
    int mTicks=2;
};

// Slot zero is the total. The remaining slots follow EThreatType 2..10.
struct SThreat { std::array<std::int16_t,10> mValues{}; };
struct SDecay { std::array<float,10> mValues{}; };

struct ThreatSample {
    gpg::Vector3 mPosition;
    std::int16_t mThreat;
    EThreatType mType;
    static bool Greater(const ThreatSample& a,const ThreatSample& b) { return a.mThreat>b.mThreat; } // 0x82c570
};

struct InfluenceGrid {
    std::map<unsigned,InfluenceMapEntry> mEntries;
    std::vector<SThreat> mObserved;                                           // +0x0c
    std::vector<SThreat> mAssigned;                                           // +0x1c
    std::vector<SDecay> mDecay;                                               // +0x2c

    std::int16_t Threat(EThreatType,int army) const;                          // 0x82c740
    void Decay();                                                             // 0x82cb80
    void RecalculateAssigned();                                               // 0x82ce10
};

// The army and the simulation map are borrowed. Each cell contains one
// observed and one assigned score per army. Negative query indices sum all.
class CInfluenceMap {
public:
    CInfluenceMap()=default;                                                  // 0x82ce90
    CInfluenceMap(Sim&,SimArmy&);                                             // 0x82d520
    int Index(const gpg::Vector3&) const;                                     // 0x82cf30
    gpg::Vector3 Center(int index) const;                                     // 0x82cf90
    std::int16_t ThreatAt(int x,int z,int ring,bool restrictArea,
                          EThreatType,int army=-1) const;                      // 0x82d3e0
    std::int16_t ThreatAt(int index,int ring,bool restrictArea,
                          EThreatType,int army=-1) const;                      // 0x82d4f0
    std::int16_t ThreatAt(const gpg::Vector3&,int ring,bool restrictArea,
                          EThreatType,int army=-1) const;                      // 0x82e110
    std::int16_t ThreatAt(const gpg::Vector3&,int ring,bool restrictArea,
                          EThreatType,EAlliance) const;                       // 0x82e140
    std::int16_t ThreatBetween(const gpg::Vector3& from,const gpg::Vector3& to,
                               bool restrictArea,EThreatType,int army=-1) const; // 0x82e240
    ThreatSample HighestThreat(int ring,bool restrictArea,EThreatType,int army=-1) const; // 0x82e3a0
    ThreatSample HighestThreat(int ring,bool restrictArea,EThreatType,EAlliance) const; // 0x82e5d0
    ThreatSample HighestThreat(int ring,const gpg::Vector3& center,float radius,
                               bool restrictArea,EThreatType,int army=-1) const; // 0x82e970
    ThreatSample HighestEnemyThreat(const gpg::Vector3& center,float radius) const; // 0x82ec00
    void ThreatsAround(std::vector<ThreatSample>&,const gpg::Vector3&,int ring,
                       bool restrictArea,EThreatType,int army=-1) const;       // 0x82efc0
    void EnemyThreatsAround(std::vector<ThreatSample>&,const gpg::Vector3&,
                            int ring,EThreatType) const;                      // 0x82f2a0
    gpg::Rect2i SearchBounds(int x,int z,int ring,bool restrictArea) const;
    void Insert(EntId,const gpg::Vector3&,RUnitBlueprint&);                    // 0x82cfe0
    void Remove(EntId);                                                       // 0x82d260
    void Refresh(EntId,const gpg::Vector3&,RUnitBlueprint&);                   // 0x82d300
    void Update();                                                            // 0x82d8d0
    void Assign(int army,const gpg::Vector3&,EThreatType,std::int16_t threat,
                float decay=-1.f);                                            // 0x82deb0

    SimArmy* mArmy=nullptr;
    int mCount=0,mWidth=0,mHeight=0,mCellSize=0;                              // +0x04..0x10
    std::map<unsigned,int> mLocations;                                        // +0x14
    std::vector<InfluenceGrid> mCells;                                         // +0x20
};

void INFLUENCE_RegisterArchive();
} // namespace Moho
