#pragma once
#include "Camera.h"
#include "PrimitiveBatch.h"

namespace Moho::draw::mini {
struct Layout {
    gpg::Rect2f content,uv;
    Layout(gpg::Rect2i playable,int width,int height,gpg::Rect2f bounds);     // 0xa03982
    void Screen(PrimitiveBatch&,float width,float height) const;
    void Layer(PrimitiveBatch&) const;
};

// Binding a primitive program and the solid texture belongs to the active
// graphics device. The batch recorder can exercise the same projection.
struct OutlineTarget {
    virtual ~OutlineTarget()=default;
    virtual PrimitiveBatch& Queue()=0;
    virtual void Bind(const char* technique,unsigned color)=0;
};
void DrawOutline(OutlineTarget&,const Camera& mini,const Camera* view,float y,bool primary); // 0xa046a0
} // namespace Moho::draw::mini
