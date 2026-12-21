#include "PrimitiveBatch.h"
#include "gpg/fastvector.h"
#include <algorithm>

namespace Moho {
namespace {
constexpr gpg::Matrix4 identity{{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
unsigned Width(PrimitiveBatch::Primitive p) {
    return p==PrimitiveBatch::Primitive::Quads ? 4 : p==PrimitiveBatch::Primitive::Triangles ? 3 : 2;
}
unsigned TopologyOf(PrimitiveBatch::Primitive p) {
    return p==PrimitiveBatch::Primitive::PointPairs ? 1 : p==PrimitiveBatch::Primitive::Lines ? 2 : 4;
}
} // namespace

PrimitiveBatch::PrimitiveBatch() : mView(identity),mProjection(identity) {
    mVertices.reserve(MaxVertices); // 0x43d130
    mIndices.reserve(MaxIndices);   // 0x43d360
}

void PrimitiveBatch::Flush() {
    if (Empty()) return;
    Submit();
    mVertices.clear();
    mIndices.clear();
}

void PrimitiveBatch::SetView(const gpg::Matrix4& view) { // 0x43a8d0
    Flush();
    mView=view;
    mTransformsChanged=true;
}
void PrimitiveBatch::SetProjection(const gpg::Matrix4& projection) { // 0x43a920
    Flush();
    mProjection=projection;
    mTransformsChanged=true;
}
void PrimitiveBatch::SetTransforms(const gpg::Matrix4& view,const gpg::Matrix4& projection) { // 0x43a970
    Flush();
    mView=view;
    mProjection=projection;
    mTransformsChanged=true;
}

void PrimitiveBatch::PushVertex(const TextureVertex& src) { // 0x43c0e0, 0x43d260
    TextureUV uv{mBias.u+src.texCoord.u*mScale.u,mBias.v+src.texCoord.v*mScale.v};
    mVertices.emplace_back(src.position,src.color,uv);
}

void PrimitiveBatch::Begin(unsigned topology,unsigned vertices,unsigned indices) {
    if (!Empty() && (mTopology!=topology || mVertices.size()+vertices>MaxVertices ||
                     mIndices.size()+indices>MaxIndices)) Flush();
    mTopology=topology;
}

void PrimitiveBatch::QuadIndices(unsigned a,unsigned b,unsigned c,unsigned d) {
    for (auto i : {a,b,c,c,d,a}) mIndices.push_back(std::uint16_t(i));
}

void PrimitiveBatch::DrawPoint(const TextureVertex& v) { // 0x43bb60
    // This path checks for triangle topology and space for two, then
    // switches to lines and appends just one vertex and one index.
    Begin(4,2,2);
    mTopology=2;
    auto i=mVertices.size();
    PushVertex(v);
    mIndices.push_back(std::uint16_t(i));
}
void PrimitiveBatch::DrawLine(const TextureVertex& a,const TextureVertex& b) { // 0x43b8c0
    Begin(2,2,2);
    auto i=mVertices.size();
    PushVertex(a);
    PushVertex(b);
    mIndices.push_back(std::uint16_t(i));
    mIndices.push_back(std::uint16_t(i+1));
}
void PrimitiveBatch::DrawTriangle(const TextureVertex& a,const TextureVertex& b,
                                  const TextureVertex& c) { // 0x43b570
    Begin(4,3,3);
    auto i=mVertices.size();
    PushVertex(a);
    PushVertex(b);
    PushVertex(c);
    for (unsigned j=0;j<3;++j) mIndices.push_back(std::uint16_t(i+j));
}
void PrimitiveBatch::DrawQuad(const TextureVertex& a,const TextureVertex& b,
                              const TextureVertex& c,const TextureVertex& d) { // 0x43aff0
    Begin(4,4,6);
    unsigned i=unsigned(mVertices.size());
    PushVertex(a);
    PushVertex(b);
    PushVertex(c);
    PushVertex(d);
    QuadIndices(i,i+1,i+2,i+3);
}
void PrimitiveBatch::DrawQuad(gpg::Vector3 a,gpg::Vector3 b,gpg::Vector3 c,gpg::Vector3 d,
                              std::uint32_t color) { // 0x43b3d0
    DrawQuad({a,color,{0,0}},{b,color,{0,1}},{c,color,{1,1}},{d,color,{1,0}});
}

unsigned PrimitiveBatch::Space(unsigned width) const {
    const unsigned v=unsigned(mVertices.size()),i=unsigned(mIndices.size());
    if (v>=MaxVertices || i>=MaxIndices) return 0;
    return std::min((MaxVertices-v)/width,(MaxIndices-i)/(width==4 ? 6 : width));
}

void PrimitiveBatch::Draw(Primitive p,const TextureVertex* src,unsigned count) { // 0x43bd40
    if (!count || !src) return;
    Begin(TopologyOf(p),0,0);
    const unsigned width=Width(p);
    while (count) {
        unsigned n=std::min(count,Space(width));
        if (!n) { Flush(); continue; }
        unsigned base=unsigned(mVertices.size());
        for (unsigned i=0;i<n*width;++i) PushVertex(*src++);
        if (width==4) {
            for (unsigned i=0;i<n;++i,base+=4) QuadIndices(base,base+1,base+2,base+3);
        } else {
            for (unsigned i=0;i<n*width;++i) mIndices.push_back(std::uint16_t(base+i));
        }
        count-=n;
    }
}

void PrimitiveBatch::DrawIndexed(Primitive p,const TextureVertex* src,unsigned vertexCount,
                                 const std::uint16_t* indices,unsigned count) { // 0x43c160
    if (!count && p!=Primitive::Lines) return;
    if (count && (!src || !vertexCount || !indices)) return;
    Begin(TopologyOf(p),0,0);
    const unsigned width=Width(p);
    constexpr std::uint16_t unused=0xffff;
    gpg::fastvector_n<std::uint16_t,64> remap;
    remap.resize(vertexCount,unused); // 0x43d7d0
    auto map=[&](unsigned index) { // 0x43c5b0
        auto& slot=remap[index];
        if (slot==unused) {
            slot=std::uint16_t(mVertices.size());
            PushVertex(src[index]);
        }
        return slot;
    };
    while (count) {
        unsigned n=std::min(count,Space(width));
        if (!n) {
            Flush();
            std::fill(remap.begin(),remap.end(),unused);
            continue;
        }
        const unsigned used=width==4 ? n+3 : n*width;
        for (unsigned i=0;i<used;++i) if (indices[i]>=vertexCount) return;
        if (width==4) {
            // 0x43c47b advances by one 16-bit index within this chunk,
            // while 0x43c521 advances by four per quad between chunks.
            for (unsigned i=0;i<n;++i) {
                auto a=map(indices[i]),b=map(indices[i+1]);
                auto c=map(indices[i+2]),d=map(indices[i+3]);
                QuadIndices(a,b,c,d);
            }
        } else {
            for (unsigned i=0;i<n*width;++i) mIndices.push_back(map(indices[i]));
        }
        indices+=n*width;
        count-=n;
    }
}

} // namespace Moho
