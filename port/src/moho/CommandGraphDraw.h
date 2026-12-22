#pragma once
#include "UICommandGraph.h"
#include <array>
#include <memory>
#include <string>

namespace Moho {
struct ID3DTextureSheet;
struct IGlyphRenderer;
class CD3DBatchTexture;
class PrimitiveBatch;

struct WaypointStyle {
    std::shared_ptr<ID3DTextureSheet> line;
    float aspect=1,rate=.1f;
    // Lua fields and original record order are normal, selected, highlighted.
    std::array<unsigned,3> lineColor{};
    std::array<float,3> glow{};
    std::array<unsigned,3> nodeColor{};
    std::array<float,3> scale{1,1,1};
    float arrowOffset=0;
    std::shared_ptr<CD3DBatchTexture> node,arrow;
};

using CommandStyles=std::array<WaypointStyle,46>;
enum class CommandFocus { Normal, Highlighted, Selected };

struct CommandLabel {
    std::string text;
    float x=0,y=0;
};

struct CommandGraphDraw {
    UserOrderContext& orders;
    const CommandWaypointParams& params;
    const CommandStyles& styles;
    unsigned hoveredId;
    int tick;
    float fraction;

    CommandFocus Focus(const CommandWaypoint&) const;                            // 0xa27f80
    void Line(PrimitiveBatch&,const gpg::Vector4& pixel,const CommandEdge&,bool glow) const; // 0xa28690
    CommandLabel Label(const draw::Camera&,const CommandWaypoint&,unsigned currentTick,
                       float fontDescent,lua_State* preferences) const;           // 0xa283c0
    void Node(IGlyphRenderer&,const gpg::Vector4& pixel,const CommandWaypoint&) const; // 0xa28070
};
} // namespace Moho
