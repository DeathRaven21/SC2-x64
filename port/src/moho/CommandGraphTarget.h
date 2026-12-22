#pragma once
#include "BuildOrderOverlay.h"
#include "CommandGraphDraw.h"

namespace Moho::draw {
// The same batch receives paths, node sprites, dragged footprints and text.
// Hosts can also consume the glyphs or the labels without a graphics device.
struct CommandGraphTarget : BuildOrderTarget {
    virtual IGlyphRenderer& Glyphs()=0;
    virtual void Sheet(const GraphLines::Texture&)=0;
    virtual float Descent(const CD3DFont&) const;
    virtual void Text(CD3DFont&,const CommandLabel&);
};
} // namespace Moho::draw
