#include "InfluenceMap.h"
#include "GameSort.h"
#include "GridLine.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include <limits>

namespace Moho {
namespace {
using Short=std::int16_t;
using Point=gpg::Vector3;

std::vector<int> Members(const SimArmy* owner,EAlliance relation) {
    std::vector<int> ids;
    if (!owner || (relation!=ALLIANCE_Ally && relation!=ALLIANCE_Enemy)) return ids;
    const auto& set=owner->mVariable.mSets[relation];
    if (auto* sim=owner->GetSim())
        for (unsigned a=0;a<sim->mArmies.size();++a)
            if (set.Contains(a)) ids.push_back(int(a));
    return ids;
}

float Distance2(const Point& a,const Point& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return z*z+x*x;
}

template<class Score>
ThreatSample Highest(const CInfluenceMap& map,EThreatType type,const Point* center,
                     float radius,bool enemy,Score score) {
    auto start=map.mArmy ? map.mArmy->GetStartPosition():Vector2f{};
    Point origin=enemy ? *center:Point{start.x,0,start.y};
    // The x86 lowest float sentinel is -inf. CVTTSS2SI leaves a low word
    // of zero, so a map without positive scores returns cell zero.
    float nearest=-std::numeric_limits<float>::infinity();
    int selected=0;
    Short best=0;
    for (int i=0;i<map.mCount;++i) {
        Point p=map.Center(i);
        if (center && Distance2(p,*center)>radius*radius) continue;
        Short value=score(i);
        if (value>best) {
            nearest=Distance2(origin,p);
        } else if (value==best) {
            // 0x82eea8 includes the supplied height only on ties.
            float x=origin.x-p.x,z=origin.z-p.z;
            float d=(z*z+origin.y*origin.y)+x*x;
            if (!(d<nearest)) continue;
            nearest=d;
        } else continue;
        selected=i;
        best=value;
    }
    return {map.Center(selected),best,type};
}

template<class Score>
void Around(const CInfluenceMap& map,std::vector<ThreatSample>& out,const Point& center,
            int ring,bool restrictArea,EThreatType type,Score score) {
    auto* sim=map.mArmy ? map.mArmy->GetSim():nullptr;
    if (!sim || map.mWidth<=0) return;
    int index=map.Index(center);
    auto b=map.SearchBounds(index%map.mWidth,index/map.mWidth,ring,restrictArea);
    for (int z=b.y0;z<=b.y1;++z) {
        for (int x=b.x0;x<=b.x1;++x) {
            int i=z*map.mWidth+x;
            Short value=score(map.mCells[i]);
            if (value<=0) continue;
            Point p=map.Center(i);
            out.push_back({p,value,type});
            sim->mSync.Update(&value,sizeof value);
            sim->mSync.Update(&p,sizeof p);
        }
    }
    // Synchronization observes row-major traversal before sorting.
    std::uint32_t digest[4];
    sim->mSync.Final(digest);
    SIM_Log(*sim,"after GetThreatsAroundPosition checksum=%s\n",gpg::MD5Context::Hex(digest).c_str());
    GameSort(out.begin(),out.end(),int(out.size()),ThreatSample::Greater);
}
} // namespace

Short CInfluenceMap::ThreatAt(const Point& pos,int ring,bool restrictArea,EThreatType type,
                              EAlliance relation) const {
    Short sum=0;
    for (int army:Members(mArmy,relation))
        sum=Short(sum+ThreatAt(pos,ring,restrictArea,type,army));
    return sum;
}

Short CInfluenceMap::ThreatBetween(const Point& from,const Point& to,bool restrictArea,
                                  EThreatType type,int army) const {
    if (mWidth<=0 || mHeight<=0) return 0;
    int a=Index(from),b=Index(to);
    GridLine line(float(a%mWidth)+.5f,float(a/mWidth)+.5f,float(b%mWidth)+.5f,float(b/mWidth)+.5f,1);
    Short sum=0;
    do {
        sum=Short(sum+ThreatAt(line.cellX^line.maskX,line.cellY^line.maskY,0,restrictArea,type,army));
        int x=line.cellX+1,y=line.cellY+1;
        if ((float(x)-line.x1)*line.dy < (float(y)-line.y1)*line.dx) line.cellX=x;
        else line.cellY=y;
    } while (float(line.cellX)<=line.x1 && float(line.cellY)<=line.y1);
    return sum;
}

ThreatSample CInfluenceMap::HighestThreat(int ring,bool restrictArea,EThreatType type,int army) const {
    return Highest(*this,type,nullptr,0,false,[&](int i) {
        return ring==0 ? mCells[i].Threat(type,army):ThreatAt(i,ring,restrictArea,type,army);
    });
}

ThreatSample CInfluenceMap::HighestThreat(int ring,bool restrictArea,EThreatType type,EAlliance relation) const {
    auto armies=Members(mArmy,relation);
    return Highest(*this,type,nullptr,0,false,[&](int i) {
        Short value=0;
        // With nonzero rings, 0x82e7f5 overwrites the per-cell score
        // for each matching army, retaining the last one.
        for (int army:armies)
            value=ring==0 ? Short(value+mCells[i].Threat(type,army)):ThreatAt(i,ring,restrictArea,type,army);
        return value;
    });
}

ThreatSample CInfluenceMap::HighestThreat(int ring,const Point& center,float radius,
                                         bool restrictArea,EThreatType type,int army) const {
    return Highest(*this,type,&center,radius,false,[&](int i) {
        return ring==0 ? mCells[i].Threat(type,army):ThreatAt(i,ring,restrictArea,type,army);
    });
}

ThreatSample CInfluenceMap::HighestEnemyThreat(const Point& center,float radius) const {
    auto armies=Members(mArmy,ALLIANCE_Enemy);
    return Highest(*this,THREATTYPE_Overall,&center,radius,true,[&](int i) {
        Short value=0;
        for (int army:armies)
            if (mCells[i].Threat(THREATTYPE_Overall,army)>0)
                value=ThreatAt(i,1,true,THREATTYPE_Overall,army);
        return value;
    });
}

void CInfluenceMap::ThreatsAround(std::vector<ThreatSample>& out,const Point& center,int ring,
                                 bool restrictArea,EThreatType type,int army) const {
    Around(*this,out,center,ring,restrictArea,type,[=](const InfluenceGrid& cell) {
        return cell.Threat(type,army);
    });
}

void CInfluenceMap::EnemyThreatsAround(std::vector<ThreatSample>& out,const Point& center,
                                      int ring,EThreatType type) const {
    auto armies=Members(mArmy,ALLIANCE_Enemy);
    Around(*this,out,center,ring,true,type,[&](const InfluenceGrid& cell) {
        Short sum=0;
        for (int army:armies) sum=Short(sum+cell.Threat(type,army));
        return sum;
    });
}
} // namespace Moho
