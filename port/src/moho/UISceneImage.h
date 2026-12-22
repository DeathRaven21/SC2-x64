#pragma once
#include "DrawMath.h"
#include <cstdint>
#include <memory>

namespace Moho {
struct ID3DTextureSheet;
struct ID3DDeviceResources;
namespace ui {
struct Element;
class SceneTextures;

// Copies share only the underlying sheet. Scrolling, rotation and both
// pivots belong to the individual control.
struct SceneImage {
    std::shared_ptr<ID3DTextureSheet> sheet;                                      // +0xa0
    draw::Point2 pivot{},scroll{},uvPivot{};                                     // +0xa8, 0xc8, 0xdc
    float uvAngle=0;                                                            // +0xd4
    bool tiled=false,hasPivot=false,hasUVPivot=false;                              // +0xd0, 0xb0, 0xd8

    void SetTexture(Element&,ID3DDeviceResources*,const char*,                    // 0xb17f00
                    SceneTextures* queue=nullptr,unsigned width=0,unsigned height=0);
    void Refresh(Element&,ID3DDeviceResources*,SceneTextures* queue=nullptr,       // 0xb182e0
                 unsigned width=0,unsigned height=0);
    void SetPixels(Element&,ID3DDeviceResources&,unsigned width,unsigned height,    // 0xb18110
                   const std::uint8_t* rgba,std::size_t size);
    void Update(Element&,float elapsed) const;                                   // 0xb17ae0
    void Tile(Element&,unsigned width,unsigned height,                           // 0xb18340
              const ID3DTextureSheet* cached=nullptr) const;
    void SetUVPivot(draw::Point2);                                               // 0xb18420
};
} // namespace ui
} // namespace Moho