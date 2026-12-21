#pragma once
#include "Geometree.h"

namespace Moho::draw {

struct GeometreeSplit {
    using Index=Geometree::Index;
    gpg::AxisAlignedBox left,right;

    // X, Y, Z in turn, each at one half, one quarter, three quarters.
    GeometreeSplit(const gpg::AxisAlignedBox&,Index mode);                      // 0x492740
    Index Imbalance(const gpg::Vector3* positions,size_t count,
                    const std::vector<Index>& indices) const;                  // 0x4923f0
};

// The builder appends indices to output. The runtime mesh is bound separately.
// Use Reset before reusing an existing tree with different geometry.
bool BuildGeometree(Geometree&,const gpg::Vector3* positions,size_t count,
                    const Geometree::Index* indices,size_t indexCount,
                    std::vector<Geometree::Index>& output);                    // 0x490350

} // namespace Moho::draw
