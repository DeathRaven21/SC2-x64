#pragma once
#include "SelectionPass.h"
#include "LifeBarPass.h"
#include "ResourceIcons.h"
#include "ProjectileIcons.h"
#include "StrategicIconRenderer.h"
#include <memory>

namespace Moho {
struct ShaderBindings;
class STIMap;
class BatchTextureCache;
class PrimBatcher;
struct ResourceFactoryHost;
class UserFrameReceiver;
class CameraUpdate;
class IUIManager;
namespace draw {

// Create after the graphics device and shader library, and destroy first.
// Draw inside the active world scene after the blended geometry.
class UnitOverlay {
    struct Graphics;
    std::unique_ptr<Graphics> graphics;
public:
    explicit UnitOverlay(ShaderBindings&);
    ~UnitOverlay();
    // The blueprint post-load and all passes must use the same texture cache.
    ResourceFactoryHost& ResourceHost();
    BatchTextureCache& Textures();
    PrimBatcher& Primitives();
    void LoseResources();
    void RestoreResources();
    const StrategicIconState& LoadIcons(const LuaObject& colors,lua_State* ui);
    bool DrawBuildOrders(const Camera&,const UserOrderContext&,const STIMap&);
    bool DrawIcons(UserFrameReceiver&,const UserOrderContext&,const StrategicIconFrame&,
                   const StrategicIconSettings& settings=defaultStrategicIcons);
    bool DrawResources(const Camera&,const IResources&,const STIMap&,float elapsed,
                       const ResourceIconSettings& settings=defaultResourceIcons);
    bool DrawProjectiles(UserFrameReceiver&,const UserOrderContext&,const Camera&,float distance,
                         float fraction,float elapsed,
                         const ProjectileIndicatorSettings& settings=defaultProjectileIndicators);
    bool DrawProjectileArcs(UserFrameReceiver&,const Camera&,float fraction,
                            const ProjectileIndicatorSettings& settings=defaultProjectileIndicators);
    bool DrawEconomy(IUIManager&,const UserFrameReceiver&,const CameraUpdate&,
                     const Camera&,float fraction);
    void ClearEconomyLabels();
    unsigned IconCount() const;
    unsigned ResourceCount() const;

    SelectionPass selection;
    unsigned bracketCount=0,barCount=0;
    unsigned BuildCount() const;
    // The eye focus and viewing army are supplied by the active viewport.
    bool DrawBars(UserFrameReceiver&,const UserOrderContext&,const LifeBarView&,
                  const LifeBarSettings& settings=defaultLifeBars);
    bool DrawSelection(const Camera&,const UserFrameReceiver&,const UserOrderContext&,
                       float fraction,float seconds);
};
} // namespace draw
} // namespace Moho
