#include "influence_host.h"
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
    static void Blank() {
        SThreat threat;
        SDecay rates;
        for (auto x:threat.mValues) Require(!x);
        for (auto x:rates.mValues) Require(!x);
        CInfluenceMap empty;
        Require(!empty.mArmy && !empty.mCellSize && empty.mLocations.empty() && empty.mCells.empty());
        InfluenceGrid cell;
        cell.Decay();
        for (int j=0;j<=10;++j) Require(!cell.Threat(EThreatType(j),-1));
        Require(empty.Index({})==0 && empty.ThreatAt(gpg::Vector3{},0,false,THREATTYPE_Overall)==0);
        empty.Assign(-1,{},THREATTYPE_Air,2);
    }
    Native(int w,int h,int count) : terrain(w,h) {
        army.sim=&sim;
        sim.mMap=&terrain;
        sim.mArmies.resize(count);
        Init(sim,army);
        Require(map.mWidth==w/32 && map.mHeight==h/32);
        Require(!Get(0,THREATTYPE_Air,count));
        Assign(count,{},THREATTYPE_Air,3,1.f);
    }
    void Restrict(Area a) { Require(terrain.SetPlayableArea({a.x0,a.z0,a.x1,a.z1})); }
};
} // namespace influence

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return influence::Cases<influence::Native>(argc>1?std::atoi(argv[1]):4096);
}
