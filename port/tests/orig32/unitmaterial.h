#pragma once
#include "shader_library.h"
#include "../unitmaterial_fixture.h"

namespace unitmaterial {
using sh32::Text;
struct Blueprint { int index;Text text[20];int ordinal; };
struct Sheet { U* slots;U id; };
struct Ref { Sheet* sheet;U control; };
struct Binding { U stages,sampler; };
struct Pass { int programs[5];U bound;Binding bindings[14]; };
struct Material {
    Text file,technique;
    sh32::Vector<sh32::Define> defines;
    Text state;
    U prefix[4];
    Ref textures[12];
    Text samplers[8];
    Pass passes[6];
    uint8_t blend,alpha,animateUV,pad;
    U mode;
    int ordinal;
};
static_assert(sizeof(Material)==0x4f0 && sizeof(Pass)==0x88 && sizeof(Blueprint)==0x238);
} // namespace unitmaterial