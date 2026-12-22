#include "NavigationDiagnostics.h"
#include "NavigationDirections.h"
#include "NavigationPaths.h"

namespace Moho {
unsigned RecordRouteOwner(NavigationRouteOwners& owners,const NavigationRouteState& s,unsigned id) {
    return owners.emplace(&s,id).first->second;
}

std::weak_ptr<NavigationRoute> PendingNavigationRoute(const NavigationAgent& a) {
    return a.mRoutes[1];
}

std::weak_ptr<NavigationRoute> LocalNavigationRoute(const NavigationAgent& a) {
    return a.mRoutes[0];
}

gpg::ByteString DescribeNavigationRoute(const NavigationRoute& route) {
    auto* request=dynamic_cast<const PlannedRoute*>(&route);
    auto& s=route.State();
    auto cell=s.mStarts.empty() ? SOCellPos{-1,-1}:s.mStarts.begin()->second.mCell;
    auto id=s.mDirections && s.mDirectionStorage ? s.mDirectionStorage->id:0;
    return gpg::ByteString::Formatted("pid[%d->%d] src[%d,%d] goal[%d,%d]",
        request ? int(request->Id()):0,int(id),cell.x,cell.z,s.mRequested.x,s.mRequested.z);
}

gpg::ByteString DescribeNavigationAgent(const NavigationAgent& a) {
    gpg::ByteString text;
    if (auto current=a.ActiveRoute())
        text.AppendFormat("pcurr[%s]",DescribeNavigationRoute(*current).Text());
    if (auto local=LocalNavigationRoute(a).lock())
        text.AppendFormat("plocal[%s]",DescribeNavigationRoute(*local).Text());
    return text;
}

gpg::ByteString DescribeRouteSources(const NavigationRoute& route) {
    gpg::ByteString text;
    auto& starts=route.State().mStarts;
    if (starts.empty()) return text;
    text.Assign("\r\n Sources: ");
    int index=0;
    for (auto& entry:starts) {
        auto p=entry.second.mCell;
        // 0xb4e960 passes the entire start record by value. The fourth
        // format conversion consumes its packed coordinates before the cost.
        int packed=int(p.z)*65536+std::uint16_t(p.x);
        text.AppendFormat("%d(pos[%d,%d] dist[%d]) ",index++,p.x,p.z,packed);
    }
    return text;
}
} // namespace Moho
