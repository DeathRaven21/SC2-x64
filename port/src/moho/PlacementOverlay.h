#pragma once
#include "BuildOrderOverlay.h"
#include "UserWorldView.h"
#include <memory>
#include <vector>

namespace gpg::gal { class Renderer; }
namespace Moho {
class UserWorldInput;
class UIBuildDragger;
class ShaderPrograms;
struct ID3DDeviceResources;

namespace draw {
struct TerrainTargets;
class UnitOverlay;

enum class PlacementState { Valid,Blocked,Unaffordable };                     // preview +0x54
struct BuildGhost {
    const RUnitBlueprint* blueprint=nullptr;
    gpg::Vector3 position{};
    unsigned color=0;
    PlacementState state=PlacementState::Blocked;
};

// References belong to the player session. These checks never issue orders.
class BuildPreview {
    UserOrderContext& orders;
    UserWorldView& view;
    WorldOrderServices& services;
public:
    BuildPreview(UserOrderContext& o,UserWorldView& v,WorldOrderServices& s)
        : orders(o),view(v),services(s) {}
    BuildGhost Site(const UIBuildDragger&,const WorldOrderEvent&,gpg::Vector3,unsigned count) const;
    BuildGhost TemplateSite(const RUnitBlueprint&,gpg::Vector3) const;
    bool Clear(const gpg::Rect2f&,bool water,bool checkPath) const;
    bool Tile(const RUnitBlueprint&,const gpg::Rect2f&,bool water) const;
    void Collect(const WorldOrderEvent&,const UIBuildDragger&,std::vector<BuildGhost>&) const;
    unsigned Draw(BuildOrderTarget&,const Camera&,const RUnitBlueprint&,
                  const std::vector<BuildGhost>&,const std::vector<UserEntity*>& visible,
                  float fadeDistance) const;
    unsigned DrawCursor(BuildOrderTarget&,const Camera&,const WorldOrderEvent&,
                        const std::vector<BuildGhost>&,const std::vector<UserEntity*>& visible,
                        float fadeDistance,bool shift) const;                  // 0xa53450
};

// Keep one per viewport. Prepare before drawing the world, then submit in the
// blended scene after the unit models. DrawBox goes last, above world icons.
class PlacementOverlay {
    struct Graphics;
    std::unique_ptr<Graphics> graphics;
public:
    PlacementOverlay(gpg::gal::Renderer&,ShaderPrograms&,ID3DDeviceResources&,UnitOverlay&);
    ~PlacementOverlay();
    bool LoadLighting(const std::string& mapDirectory);
    void SetShiftDown(bool down);                                             // wx 0x132
    bool Prepare(const UserWorldInput&,UserOrderContext&,UserWorldView&,WorldOrderServices&,
                 const WorldCursor&,const Camera&);
    bool Ready() const;
    bool Draw(const Camera&,const TerrainTargets&);
    bool DrawBox(const UserWorldInput&,const Camera&);
    const std::vector<BuildGhost>& Ghosts() const;
    unsigned ModelDraws() const;
    unsigned Tiles() const;
};
} // namespace draw
} // namespace Moho
