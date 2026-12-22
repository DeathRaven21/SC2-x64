#pragma once
#include "D3DResources.h"

namespace Moho::draw {
struct FrameQuad {
    struct Release {
        void operator()(ID3DVertexSheet* sheet) const { sheet->Release(); }
    };
    std::unique_ptr<ID3DVertexSheet,Release> sheet;
    int program=0;
};
} // namespace Moho::draw
