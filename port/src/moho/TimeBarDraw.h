#pragma once
#include "TextureVertex.h"

namespace Moho {
class PrimBatcher;

struct TimeBarRenderer {
    struct Metrics { float height,ascent,externalLeading; };
    virtual ~TimeBarRenderer()=default;
    virtual void Solid(uint32_t color)=0;
    virtual void Quad(const TextureVertex&,const TextureVertex&,
                      const TextureVertex&,const TextureVertex&)=0;
    virtual void Line(const TextureVertex&,const TextureVertex&)=0;
    virtual Metrics Font(int size,const char* name)=0;
    virtual float Width(const char* text)=0;
    virtual void Text(const char*,gpg::Vector3 position,gpg::Vector3 horizontal,
                      gpg::Vector3 vertical,uint32_t color,float limit)=0;
};

// 0x519de0. seconds is ren_FrameTimeSeconds (0x15268dc).
void DrawTimeBar(PrimBatcher&,float x,float y,float width,float height,float seconds=1.f);
void DrawTimeBar(TimeBarRenderer&,float x,float y,float width,float height,float seconds=1.f);
} // namespace Moho
