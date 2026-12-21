#pragma once
#include "statvalues.h"
#include "../debugdraw_fixture.h"

namespace debugdraw {
struct Segment { Vec a,b; U first,last; };
struct Label { Vec origin; stats32::Text text; int height; U color; };
struct World { Vec origin,x,y; stats32::Text text; int height; U color; };
struct Screen { Point origin; stats32::Text text; int height; U color; };
struct Quad { Vec v[4]; U color; };
template<class T> using Vector=stats32::Vector<T>;
struct Queue {
    Vector<Segment> lines;
    Vector<Label> labels;
    Vector<World> world;
    Vector<Screen> screen;
    Vector<Quad> quads;
};
static_assert(sizeof(Segment)==0x20 && sizeof(Label)==0x30 && sizeof(World)==0x48 &&
              sizeof(Screen)==0x2c && sizeof(Quad)==0x34 && sizeof(Queue)==0x50);

template<class T,unsigned N>
inline void Init(Vector<T>& out,T (&data)[N]) { out={0,data,data+N,data+N}; }
} // namespace debugdraw
