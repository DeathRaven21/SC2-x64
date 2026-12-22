#pragma once
#include "gpg/ByteString.h"
#include <map>
#include <memory>

namespace Moho {
class NavigationAgent;
class NavigationRoute;
struct NavigationRouteState;

// Request handles can share a path. The memory dump keeps the first id.
using NavigationRouteOwners=std::map<const NavigationRouteState*,unsigned>;
unsigned RecordRouteOwner(NavigationRouteOwners&,const NavigationRouteState&,unsigned); // 0xb4fce0
std::weak_ptr<NavigationRoute> PendingNavigationRoute(const NavigationAgent&); // 0xb41730
std::weak_ptr<NavigationRoute> LocalNavigationRoute(const NavigationAgent&);   // 0xb35a10
gpg::ByteString DescribeNavigationAgent(const NavigationAgent&);               // 0xb373d0
gpg::ByteString DescribeNavigationRoute(const NavigationRoute&);               // 0xb4e880
gpg::ByteString DescribeRouteSources(const NavigationRoute&);                  // 0xb4e8f0
} // namespace Moho
