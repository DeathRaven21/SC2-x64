#pragma once
#include "UICommandGraph.h"
#include <string>

namespace Moho {
struct IGlyphRenderer;
class PrimitiveBatch;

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
