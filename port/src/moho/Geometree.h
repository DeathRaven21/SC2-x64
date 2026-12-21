#pragma once
#include "Frustum.h"
#include <cstdint>
#include <memory>
#include <vector>

namespace Moho::draw {

struct Geometree {
    using Index=std::uint32_t;

    struct Node {
        gpg::AxisAlignedBox box{};
        Index renderLeaf=0,collisionLeaf=0;
        Index minVertex=~0u,maxVertex=0,firstIndex=~0u,triangles=0;
        std::unique_ptr<Node> left,right;
    };

    struct Range {
        Index minVertex=~0u,maxVertex=0;
        Index firstIndex=~0u,endIndex=0; // endIndex is exclusive, maxVertex is inclusive
    };

    // The mesh owns these buffers. The caller must keep them alive until
    // all queries using this view have finished. Counts include the bases.
    struct Mesh {
        const Index* indices=nullptr;
        size_t indexCount=0;
        const void* vertices=nullptr;
        size_t vertexCount=0,stride=0;
        Index baseVertex=0,baseIndex=0;
        Index GetIndex(Index i) const;
    };

    Index renderThreshold,collisionThreshold;
    float maxDiagonal;
    Mesh mesh;
    std::unique_ptr<Node> root;
    gpg::Vector3 centroid{};

    Geometree(Index render,Index collision,float diagonal)                      // 0x4901d0
        : renderThreshold(render),collisionThreshold(collision),maxDiagonal(diagonal) {}
    void Reset() { root.reset(); }                                             // 0x490320
    bool ReadNodes(const std::uint8_t*& cursor,const std::uint8_t* end);        // 0x493180
    void RefreshRanges();                                                      // 0x490a80, 0x4930c0

    Range VisibleRange(const Frustum&) const;                                  // 0x490f20
    Range VisibleRange(const gpg::Sphere&) const;                               // 0x490f70
    void VisibleRanges(const Frustum&,std::vector<Range>& out,Index mergeGap,
                       Index minTriangles) const;                              // 0x490fb0
    void VisibleRanges(const gpg::Sphere&,std::vector<Range>& out,Index mergeGap,
                       Index minTriangles) const;                              // 0x491010
    void VisibleRanges(const gpg::Sphere&,const Frustum&,std::vector<Range>& out) const; // 0x491050
};

} // namespace Moho::draw
