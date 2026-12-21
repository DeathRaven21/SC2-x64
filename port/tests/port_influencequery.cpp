#include "influence_host.h"
#include "influencequery_fixture.h"
#include "../src/moho/GameSort.h"
#include <windows.h>

namespace influence {
struct Army : SimArmy {
    Sim* sim=nullptr;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};

struct Native : Map {
    Sim sim;
    Army army;
    STIMap terrain;
    Native(int w,int h,int count) : terrain(w,h) {
        army.sim=&sim;
        sim.mMap=&terrain;
        sim.mArmies.resize(count);
        Init(sim,army);
    }
    void Restrict(Area a) { Require(terrain.SetPlayableArea({a.x0,a.z0,a.x1,a.z1})); }
    void Start(Point p) { army.SetStartPosition({p.x,p.z}); }
    void Add(U a,int relation) { army.mVariable.mSets[relation].Add(a); }
    S Alliance(Point p,int ring,bool limit,int t,int relation) {
        return map.ThreatAt(Position(p),ring,limit,EThreatType(t),EAlliance(relation));
    }
    S Between(Point p,Point q,bool limit,int t,int a) {
        return map.ThreatBetween(Position(p),Position(q),limit,EThreatType(t),a);
    }
    static Sample Result(const ThreatSample& sample) {
        auto v=sample.mPosition;
        return {{v.x,v.y,v.z},sample.mThreat,sample.mType};
    }
    Sample Highest(int kind,Point p,float radius,int ring,bool limit,int t,int a) {
        auto type=EThreatType(t);
        if (kind==0) return Result(map.HighestThreat(ring,limit,type,a));
        if (kind==1) return Result(map.HighestThreat(ring,limit,type,EAlliance(a)));
        if (kind==2) return Result(map.HighestThreat(ring,Position(p),radius,limit,type,a));
        return Result(map.HighestEnemyThreat(Position(p),radius));
    }
    void Around(Point p,int ring,bool limit,int t,int a,bool append) {
        std::vector<ThreatSample> out;
        auto trace=[&]{
            U digest[4]{};
            sim.mSync.Final(digest);
            for (auto v:digest) Show(v);
            Show(out.size());
            for (auto& sample:out) ShowSample(Result(sample));
        };
        map.ThreatsAround(out,Position(p),ring,limit,EThreatType(t),a);
        trace();
        if (!append) out.clear();
        map.EnemyThreatsAround(out,Position(p),ring,EThreatType(t));
        trace();
    }
    static void Insert(const std::vector<Sample>& input) {
        std::vector<ThreatSample> data;
        data.reserve(input.size());
        for (auto& v:input)
            data.insert(data.size()&1 ? data.begin():data.end(),{Position(v.position),v.value,EThreatType(v.type)});
        data.insert(data.begin()+1,data[0]);
        for (auto& sample:data) ShowSample(Result(sample));
    }
    static void Sort(std::vector<Sample>& values,int budget) {
        std::vector<ThreatSample> native;
        for (auto& v:values) native.push_back({Position(v.position),v.value,EThreatType(v.type)});
        GameSort(native.begin(),native.end(),budget,ThreatSample::Greater);
        for (std::size_t i=0;i<native.size();++i) values[i]=Result(native[i]);
    }
};
} // namespace influence

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return influence::Queries<influence::Native>(argc>1?std::atoi(argv[1]):1024);
}
