#pragma once
#include "../src/moho/LifeBarLabels.h"
#include "barlabels_fixture.h"

namespace barlabels {
using namespace Moho;
struct FontTarget final : draw::LifeBarFont {
    float height=0;
    bool Acquire(int size,const char* face) override {
        if (!height) height=Font(size,face);
        return true;
    }
    float Width(const char* text) override { return Measure(text); }
    float Height() const override { return height; }
    void Text(draw::Point2 p,const char* text,unsigned color) override { Draw(p.x,p.y,text,color); }
};
} // namespace barlabels
