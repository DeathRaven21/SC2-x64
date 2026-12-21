#pragma once
#include "TextureVertex.h"
#include <vector>

namespace Moho {

// Geometry queue used by the primitive batch renderer. Submit consumes the
// current vertex/index ranges synchronously before Flush empties them.
class PrimitiveBatch {
public:
    static constexpr unsigned MaxVertices=8192;
    static constexpr unsigned MaxIndices=12288;
    enum class Primitive { PointPairs, Lines, Triangles, Quads };

    PrimitiveBatch();
    PrimitiveBatch(const PrimitiveBatch&)=delete;
    PrimitiveBatch& operator=(const PrimitiveBatch&)=delete;
    virtual ~PrimitiveBatch()=default;

    void Flush();
    void SetView(const gpg::Matrix4&);
    void SetProjection(const gpg::Matrix4&);
    void SetTransforms(const gpg::Matrix4& view,const gpg::Matrix4& projection);

    void PushVertex(const TextureVertex&);
    void DrawPoint(const TextureVertex&);
    void DrawLine(const TextureVertex&,const TextureVertex&);
    void DrawTriangle(const TextureVertex&,const TextureVertex&,const TextureVertex&);
    void DrawQuad(const TextureVertex&,const TextureVertex&,const TextureVertex&,const TextureVertex&);
    void DrawQuad(gpg::Vector3 a,gpg::Vector3 b,gpg::Vector3 c,gpg::Vector3 d,std::uint32_t color);
    void Draw(Primitive,const TextureVertex*,unsigned primitiveCount);
    void DrawIndexed(Primitive,const TextureVertex*,unsigned vertexCount,
                     const std::uint16_t* indices,unsigned primitiveCount);

    bool Empty() const { return mVertices.empty(); }
    const auto& Vertices() const { return mVertices; }
    const auto& Indices() const { return mIndices; }
    unsigned Topology() const { return mTopology; }

protected:
    virtual void Submit()=0;
    std::vector<TextureVertex> mVertices;                                        // +0x30
    std::vector<std::uint16_t> mIndices;                                        // +0x40
    unsigned mTopology=0;                                                       // +0x50
    TextureUV mBias{0,0},mScale{1,1};                                           // +0x7c, +0x84
    gpg::Matrix4 mView,mProjection;                                              // +0x8c, +0xcc
    bool mTransformsChanged=false;                                              // +0x14c

private:
    void Begin(unsigned topology,unsigned vertices,unsigned indices);
    unsigned Space(unsigned width) const;
    void QuadIndices(unsigned a,unsigned b,unsigned c,unsigned d);
};

} // namespace Moho
