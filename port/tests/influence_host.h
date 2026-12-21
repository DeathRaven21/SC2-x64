#pragma once
#include "influence_fixture.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"

namespace influence {
using namespace Moho;
inline gpg::Vector3 Position(Point p) { return {p.x,p.y,p.z}; }
struct Map {
    CInfluenceMap map;
    Scores ScoresAt(int i,int army) {
        auto& cell=map.mCells.at(i);
        return {cell.mObserved.at(army).mValues.data(),cell.mAssigned.at(army).mValues.data(),
                cell.mDecay.at(army).mValues.data()};
    }
    void Init(Sim& sim,SimArmy& army) {
        map=CInfluenceMap(sim,army);
        army.mInfluenceMap=&map;
        Require(army.GetInfluenceMap()==&map && map.mCount==int(map.mCells.size()));
    }
    int Index(Point p) { return map.Index(Position(p)); }
    Point Center(int i) { auto v=map.Center(i);return {v.x,v.y,v.z}; }
    void Assign(int army,Point p,int type,S amount,float rate) {
        map.Assign(army,Position(p),EThreatType(type),amount,rate);
    }
    S Get(int i,int type,int a) { return map.mCells.at(i).Threat(EThreatType(type),a); }
    void Recalculate(int i) { map.mCells.at(i).RecalculateAssigned(); }
    void Decay(int i) { map.mCells.at(i).Decay(); }
    S Query(Point p,int i,int r,bool restrictArea,int type,int a) {
        auto t=EThreatType(type);
        auto v=map.ThreatAt(Position(p),r,restrictArea,t,a);
        Require(v==map.ThreatAt(i,r,restrictArea,t,a));
        Require(v==map.ThreatAt(i%map.mWidth,i/map.mWidth,r,restrictArea,t,a));
        return v;
    }
};
} // namespace influence
