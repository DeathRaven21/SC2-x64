#pragma once
#include "fxbase_fixture.h"

namespace fxbeam {
using anires::U;
using anires::Check;

struct Data : fxbase::Record {
    explicit Data(U index) : Record{index} {}
    int Blend() const { return int(i%11)-3; }
    U FirstTick() const { return i*0xaffffffdu; }
    bool Visible() const { return (i&4)!=0; }
    bool Refresh() const { return (i&8)!=0; }
    int WorldBlend() const { return int(i%29)-1; }
    bool Separate() const { return (i&16)!=0; }
    std::string Name() const { return "/beam/texture-"+std::to_string(i)+".dds"; }
    bool Textured() const { return i%3!=1; }
    bool Owned() const { return !Scripted(); }
};
} // namespace fxbeam
