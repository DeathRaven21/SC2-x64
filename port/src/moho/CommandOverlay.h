#pragma once
#include "ViewportOrders.h"
#include <string>

namespace gpg::gal { class Renderer; }
namespace Moho {
struct ID3DDeviceResources;
class ShaderPrograms;
class UserWorldInput;
namespace draw {
class UnitOverlay;
struct TerrainTargets;

// The viewport retains the graph while orders are displayed. A captured
// waypoint can independently keep that same graph alive through release.
class CommandOverlay {
    struct Graphics;
    std::unique_ptr<Graphics> graphics;
public:
    CommandOverlay(UserWorldInput&,gpg::gal::Renderer&,ShaderPrograms&,ID3DDeviceResources&,UnitOverlay&);
    ~CommandOverlay();
    bool LoadLighting(const std::string& mapDirectory);
    bool Prepare(const Camera&,const OrderVisibility&,bool shift,unsigned tick,float fraction,
                 unsigned hoveredId);
    bool Ready() const;
    bool DrawModels(const TerrainTargets&);
    bool Draw(const Camera&);
    unsigned ModelDraws() const;
    unsigned Labels() const;
};
} // namespace draw
} // namespace Moho
