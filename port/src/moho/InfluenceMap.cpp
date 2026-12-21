#include "InfluenceMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "STIMap.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
using Short=std::int16_t;

int Truncate(float value) {
    // CVTTSS2SI returns INT_MIN for a NaN or an out-of-range operand.
    return value>=-0x1p31f && value<0x1p31f ? int(value):std::numeric_limits<int>::min();
}
int Channel(EThreatType type) {
    return type==THREATTYPE_Overall ? 0:int(type)-1;
}
} // namespace

Short InfluenceGrid::Threat(EThreatType type,int army) const {
    if (unsigned(type)>THREATTYPE_Economy) return 0;
    const int index=Channel(type);
    Short value=0;
    auto add=[&](const std::vector<SThreat>& entries) {
        if (army<0) {
            for (auto& e:entries) value=Short(value+e.mValues[index]);
        } else if (unsigned(army)<entries.size()) {
            value=Short(value+entries[army].mValues[index]);
        }
    };
    add(mObserved);
    if (type!=THREATTYPE_OverallNotAssigned) add(mAssigned);
    return value;
}

void InfluenceGrid::RecalculateAssigned() {
    for (auto& threat:mAssigned) {
        auto& v=threat.mValues;
        int sum=0;
        for (unsigned i=1;i<v.size();++i) sum+=v[i];
        v[0]=Short(sum);
    }
}

void InfluenceGrid::Decay() {
    for (std::size_t a=0;a<mAssigned.size();++a) {
        auto& v=mAssigned[a].mValues;
        const auto& rates=mDecay.at(a).mValues;
        for (unsigned i=1;i<v.size();++i) {
            if (v[i]<=0) continue;
            const auto next=Short(Truncate(float(v[i])-rates[i]));
            v[i]=next<0 ? 0:next;
        }
    }
    RecalculateAssigned();
}

CInfluenceMap::CInfluenceMap(Sim& sim,SimArmy& army) : mArmy(&army),mCellSize(32) {
    if (!sim.mMap) throw std::invalid_argument("influence map requires terrain");
    mWidth=sim.mMap->Width()/mCellSize;
    mHeight=sim.mMap->Height()/mCellSize;
    auto count=std::int64_t(mWidth)*mHeight;
    if (count>std::numeric_limits<int>::max()) throw std::length_error("too many influence cells");
    mCount=int(count);
    mCells.resize(mCount);
    for (auto& cell:mCells) {
        cell.mObserved.resize(sim.mArmies.size());
        cell.mAssigned.resize(sim.mArmies.size());
        cell.mDecay.resize(sim.mArmies.size());
    }
}

int CInfluenceMap::Index(const gpg::Vector3& pos) const {
    if (mCellSize<=0 || mWidth<=0 || mHeight<=0) return 0;
    int x=std::clamp(Truncate(pos.x)/mCellSize,0,mWidth-1);
    int z=std::clamp(Truncate(pos.z)/mCellSize,0,mHeight-1);
    return mWidth*z+x;
}

gpg::Vector3 CInfluenceMap::Center(int index) const {
    if (mWidth<=0) return {};
    return {float(index%mWidth*mCellSize+mCellSize/2),0.f,float(index/mWidth*mCellSize+mCellSize/2)};
}

gpg::Rect2i CInfluenceMap::SearchBounds(int x,int z,int ring,bool restrictArea) const {
    constexpr gpg::Rect2i empty{0,0,-1,-1};
    if (!mArmy || mCellSize<=0 || ring<0) return empty;
    auto* sim=mArmy->GetSim();
    if (!sim || !sim->mMap) return empty;
    const auto& area=sim->mMap->PlayableArea();
    // The original includes both playable end cells. Intersect the search
    // before iterating so a large ring cannot wrap a signed loop counter.
    using Wide=std::int64_t;
    auto x0=std::max<Wide>(Wide(x)-ring,0);
    auto z0=std::max<Wide>(Wide(z)-ring,0);
    auto x1=std::min<Wide>(Wide(x)+ring,mWidth-1);
    auto z1=std::min<Wide>(Wide(z)+ring,mHeight-1);
    if (restrictArea) {
        x0=std::max<Wide>(x0,area.x0/mCellSize);
        z0=std::max<Wide>(z0,area.y0/mCellSize);
        x1=std::min<Wide>(x1,area.x1/mCellSize);
        z1=std::min<Wide>(z1,area.y1/mCellSize);
    }
    if (x0>x1 || z0>z1) return empty;
    return {int(x0),int(z0),int(x1),int(z1)};
}

Short CInfluenceMap::ThreatAt(int x,int z,int ring,bool restrictArea,EThreatType type,int army) const {
    auto b=SearchBounds(x,z,ring,restrictArea);
    Short sum=0;
    for (int row=b.y0;row<=b.y1;++row)
        for (int col=b.x0;col<=b.x1;++col)
            sum=Short(sum+mCells[row*mWidth+col].Threat(type,army));
    return sum;
}

Short CInfluenceMap::ThreatAt(int index,int ring,bool restrictArea,EThreatType type,int army) const {
    if (mWidth<=0) return 0;
    return ThreatAt(index%mWidth,index/mWidth,ring,restrictArea,type,army);
}

Short CInfluenceMap::ThreatAt(const gpg::Vector3& pos,int ring,bool restrictArea,EThreatType type,int army) const {
    return ThreatAt(Index(pos),ring,restrictArea,type,army);
}

void CInfluenceMap::Assign(int army,const gpg::Vector3& pos,EThreatType type,Short threat,float decay) {
    if (mCells.empty() || type<THREATTYPE_Structures || type>THREATTYPE_Economy) return;
    auto& cell=mCells[Index(pos)];
    if (unsigned(army)>=cell.mAssigned.size() || unsigned(army)>=cell.mDecay.size()) return;
    if (decay<0.f) decay=0.01f;
    // The two structure variants write the ordinary anti-air and
    // anti-surface slots. The assigned total changes at the next decay.
    if (type==THREATTYPE_StructureAntiAir) type=THREATTYPE_AntiAir;
    if (type==THREATTYPE_StructureAntiSurface) type=THREATTYPE_AntiSurface;
    int i=Channel(type);
    auto& score=cell.mAssigned[army].mValues[i];
    score=Short(score+threat);
    cell.mDecay[army].mValues[i]=float(score)*decay;
}
} // namespace Moho
