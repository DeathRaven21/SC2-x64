#include "platoon_order_host.h"
#include "platoon_stats_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/PlatoonNavigation.h"

namespace platStats {
using namespace aibrain64;
struct Native : porder::Native {
    HeightMap heights{width,width};
    STIMap map{heights};
    CAiAttackerImpl attackers[N];
    explicit Native(Case q) : porder::Native(Trial{q.i}) {
        q.Fill(heights.Data());
        sim.mMap=&map;
        sim.mWaterChecks=q.Checks();
        map.SetWater(q.Water(),q.Sea());
        for (int i=0;i<N;++i) {
            auto& bp=*types[i];
            bp.mAI.mGuardScanRadius=q.Guard(i);
            bp.mDefense.mAirThreatLevel=q.Threat(i,0);
            bp.mDefense.mSurfaceThreatLevel=q.Threat(i,1);
            bp.mDefense.mEconomyThreatLevel=q.Threat(i,2);
            units[i].mAttacker=&attackers[i];
            attackers[i].mUnit=units+i;
            auto& gun=attackers[i].mWeapons.emplace_back(std::make_unique<UnitWeapon>());
            gun->mEnabled=q.Enabled(i);
            gun->mAttributes.mMaxRadius=q.Radius(i);
        }
    }
    ~Native() {
        for (auto& u:units) u.mAttacker=nullptr;
    }
    void Compare() {
        Value(Bits(platoon.MaxRange()));Value(Bits(platoon.MinRange()));
        for (int i=-1;i<=11;++i) Value(std::uint16_t(platoon.Threat(EThreatType(i))));
    }
    void Resolve(int x,int z,int size) {
        SOCellPos cell{std::int16_t(x),std::int16_t(z)};
        Value(FindWaterCell(sim,cell,size));
        Value(cell.x);Value(cell.z);
        auto p=WorldSurfacePoint(map,cell);
        Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z));
    }
};
} // namespace platStats
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return platStats::Cases<platStats::Native>(argc,argv);
}
