#pragma once
#include "TimeBarDraw.h"
#include "BatchCache.h"
#include "D3DFont.h"
#include "PrimBatcher.h"

namespace Moho {
struct BatchRenderer final : TimeBarRenderer {
    PrimBatcher& batch;
    CD3DFont::Ptr font;
    explicit BatchRenderer(PrimBatcher& b) : batch(b) {}
    void Solid(uint32_t color) override {
        batch.SetTexture(BatchTextureCache::Get().Solid(color));
    }
    void Quad(const TextureVertex& a,const TextureVertex& b,
              const TextureVertex& c,const TextureVertex& d) override {
        batch.DrawQuad(a,b,c,d);
    }
    void Line(const TextureVertex& a,const TextureVertex& b) override { batch.DrawLine(a,b); }
    Metrics Font(int size,const char* name) override {
        font=CD3DFont::Get(size,name);
        const auto& metrics=font->Metrics();
        return {metrics.height,metrics.ascent,metrics.externalLeading};
    }
    float Width(const char* text) override { return font->Width(text); }
    void Text(const char* text,gpg::Vector3 p,gpg::Vector3 u,gpg::Vector3 v,
              uint32_t color,float limit) override {
        font->Draw(text,batch,p,u,v,color,limit);
    }
};
} // namespace Moho
