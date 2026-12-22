#pragma once
#include "UIManager.h"
#include "BatchCache.h"
#include "MauiControl.h"
#include "QuadPrimitives.h"
#include <limits>

namespace Moho {
struct UIManagerPointer {
    struct Hit {
        unsigned head=0;
        float x=0,y=0;
        CMauiControl* control=nullptr;
    };
    const CUIManager& manager;
    // A live host supplies the desktop coordinates. The last mouse event
    // already stored by the manager can be relative to a different window.
    std::function<std::pair<int,int>()> position;

    void Pick(Hit&) const;                                                    // 0xa4d3a0
    void Dump() const;                                                         // 0xa4d4e0
    template<class Batch> void Draw(Batch& batch) const {                      // 0xa4d5b0
        Hit hit;
        Pick(hit);
        auto* c=hit.control;
        if (!c) return;
        constexpr unsigned color=0xffff00ff;
        batch.SetTexture(BatchTextureCache::Get().Solid(color));
        // Lazy variable getters can run Lua. Preserve all six evaluations.
        const float top=c->mTop.Get(),left=c->mLeft.Get();
        const float right=c->mRight.Get(),width=right-c->mLeft.Get();
        const float bottom=c->mBottom.Get(),height=bottom-c->mTop.Get();
        draw::DrawQuadBorder(batch,{left,top,0},{width,0,0},{0,height,0},color,5.f,
                             nullptr,-1000.f,std::numeric_limits<float>::max());
    }
};
} // namespace Moho