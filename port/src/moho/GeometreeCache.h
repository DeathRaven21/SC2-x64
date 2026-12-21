#pragma once
#include "gpg/Geometry.h"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Moho::draw {

// One cache spans the leaves of a Geometree build. A vertex is identified
// by its address, so positions must stay in place throughout that build.
struct GeometreeCache {
    using Index=std::uint32_t;
    struct Vertex {
        const gpg::Vector3* source=nullptr;
        int slot=-1;
        float score=0;
        int live=0;
        std::vector<Index> triangles;

        void UpdateScore();                                                    // 0x493050
    };
    std::vector<Vertex> vertices;
    std::vector<Index> recent;

    void Append(const gpg::Vector3* positions,size_t count,const std::vector<Index>& indices,
                std::vector<Index>& output);                                   // 0x492920
};

} // namespace Moho::draw
