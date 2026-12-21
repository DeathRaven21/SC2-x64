#pragma once
namespace Moho {
class HeightMap;
struct NavigationRouteState;
struct PathGrid;
namespace draw { struct Camera; struct DebugDraw; }

struct DebugNavField {
    const HeightMap& map;
    const draw::Camera& camera;
    draw::DebugDraw& out;

    void Costs(const PathGrid&) const;                                         // 0x72cfe0
    void Flow(const NavigationRouteState*,float elevation,bool debugPaths) const; // 0x72d580
};
} // namespace Moho
