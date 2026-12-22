#include "navdescribe_fixture.h"
#include "../src/moho/NavigationDiagnostics.h"
#include "../src/moho/NavigationDirections.h"
#include "../src/moho/NavigationManager.h"

namespace navdescribe {
using namespace Moho;
SOCellPos Unpack(U x) { return {std::int16_t(x),std::int16_t(x>>16)}; }
struct Native {
    NavigationManager manager;
    NavigationPaths& paths=manager.Paths();
    EPathMoveType type=PMT_Land_Small_Water_Surface;
    void Describe(const Trial& d) {
        auto& a=manager.CreateAgent({1,1},{1,0});
        for (U k:{0u,1u}) {
            auto r=paths.Create(type,{2,3},0,k+1);
            auto& s=r->State();
            s.mDirectionStorage=std::make_shared<NavigationDirections>();
            s.mDirectionStorage->id=d.field[k];
            if (d.directionMask&(1u<<k)) s.mDirections=&s.mDirectionStorage->grid;
            s.mRequested=Unpack(d.requested[k]);
            if (d.handleMask&(1u<<k)) a.mRoutes[k]=r;
            for (U j=0;j<d.n[k];++j)
                s.mStarts[d.key[k][j]]={Unpack(d.cell[k][j]),0xffff};
            Text(DescribeNavigationRoute(*r).Data());
            Text(DescribeRouteSources(*r).Data());
        }
        auto refs=a.mRoutes[1].use_count();
        auto pending=PendingNavigationRoute(a);
        Out(!pending.expired());Out(pending.lock()==a.mRoutes[1]);
        pending.reset();
        Out(a.mRoutes[1].use_count()==refs);
        refs=a.mRoutes[0].use_count();
        auto weak=LocalNavigationRoute(a);
        Out(!weak.expired());Out(weak.lock()==a.mRoutes[0]);
        weak.reset();
        Out(!weak.expired());Out(a.mRoutes[0].use_count()==refs);
        Text(DescribeNavigationAgent(a).Data());
        Out(a.mRoutes[0].use_count()==refs);
    }
    void Owners(U i) {
        NavigationRouteState pathsByKey[32];
        NavigationRouteOwners owners;
        for (U j=0;j<i%68;++j)
            Out(RecordRouteOwner(owners,pathsByKey[OwnerKey(i,j)],j+1));
        Out(owners.size());Out(owners.empty()?~0u:U(owners.begin()->first-pathsByKey));
        for (const auto& [path,id]:owners) { Out(U(path-pathsByKey));Out(id); }
        for (auto it=owners.rbegin();it!=owners.rend();++it) {
            Out(U(it->first-pathsByKey));Out(it->second);
        }
    }
    void Grids() {
        paths.Clear();
        paths.CreateCosts(type,2,3);
        paths.CreateRegions(type,2,3);
        auto r=paths.Create(type,{1,1},0,1);
        paths.Clear();
        for (auto* layer:{&r->State().mCostLayer,&r->State().mRegionLayer}) {
            auto copy=*layer;
            std::weak_ptr<NavigationPathLayer> weak=copy;
            for (auto* slot:{&copy,&copy,layer}) {
                slot->reset();
                Out(bool(*slot));Out(weak.use_count());Out(!weak.expired());
            }
            weak.reset();
            Out(!weak.expired());
        }
    }
};
} // namespace navdescribe

int main(int argc,char** argv) { return navdescribe::Run<navdescribe::Native>(argc,argv); }
