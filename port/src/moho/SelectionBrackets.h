#pragma once
#include "UserBounds.h"
#include <cstdint>

namespace Moho {
class PrimitiveBatch;

namespace draw {
struct Camera;
struct RenderSelectParams {
    float sizeFudge=1.85f,heightFudge=.12f,unitScale=.75f;
    std::uint32_t color=0xffffffff;
    float minPixels=3,bracketSize=.2f;
    bool circular=false;
    float rotateSpeed=0,highlightScale=1.2f;
    bool extraHighlight=true;
};

// A selection indicator follows the interpolated mesh. Its corners use
// the current logical rotation for the four small textured quads.
struct SelectionModel {
    UserBounds& pose;
    const SSTIEntityVariableData& data;
    const gpg::AxisAlignedBox& mesh;
    const REntityBlueprint& blueprint;
    bool unit;
};

void EmitSelectionBrackets(PrimitiveBatch&,const Camera&,const RenderSelectParams&,
                           const SelectionModel&,float fraction,float scale=1); // 0xa07000
} // namespace draw
} // namespace Moho