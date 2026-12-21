#pragma once
#include "../src/moho/PrimitiveBatch.h"
#include "prim_batch_fixture.h"

namespace shapes {
using Vec=gpg::Vector3;
using Matrix=gpg::Matrix4;
using Vertex=Moho::TextureVertex;
using U=std::uint32_t;
using Index=std::uint16_t;

struct Session:Moho::PrimitiveBatch {
    void SetUV(float u,float v,float x,float y) {
        mBias={u,v};
        mScale={x,y};
    }
    void Submit() override {
        geometry::Trace(mTopology,mVertices.data(),unsigned(mVertices.size()),mIndices.data(),
                        unsigned(mIndices.size()),&mView,&mProjection,mTransformsChanged);
        if (mVertices.size()>=64) for (auto& v:mVertices) floats::Print(v);
        if (mIndices.size()>=96) for (auto n:mIndices) std::printf("%04x",unsigned(n));
        std::puts("");
    }
};
} // namespace shapes
