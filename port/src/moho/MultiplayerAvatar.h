#pragma once
#include "FrontendPlayer.h"
#include "SteamAvatar.h"

struct GSMPlayerData;
namespace Moho {
struct ID3DDeviceResources;
namespace ui { struct Element;class SceneTextures; }

struct MultiplayerAvatar {
    const FrontendPlayer* player=nullptr;
    const SteamAvatarSource* source=nullptr;
    ID3DDeviceResources* device=nullptr;
    ui::SceneTextures* textures=nullptr;

    void Apply(ui::Element*,const GSMPlayerData&) const;                      // 0xca6b30
};
} // namespace Moho
