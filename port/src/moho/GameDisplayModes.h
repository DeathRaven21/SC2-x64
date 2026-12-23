#pragma once
#include "gpg/Display.h"
#include "UIMap.h"
#include <set>
#include <tuple>

namespace Moho::display {
// Resolution storage is unsigned in GAL. The PC option list compares
// each component as a signed integer and includes the refresh rate.
struct ModeLess {
    using Mode=gpg::gal::DisplayMode;
    static auto Key(const Mode& m) { return std::tuple(int(m.width),int(m.height),int(m.refresh)); }
    bool operator()(const Mode& a,const Mode& b) const { return Key(a)<Key(b); }
};
using ModeSet=std::set<gpg::gal::DisplayMode,ModeLess>;

inline bool AddMode(ModeSet& modes,const gpg::gal::DisplayMode& mode) {
    auto it=modes.lower_bound(mode);
    if (it!=modes.end() && !modes.key_comp()(mode,*it)) return false;
    ui::CheckMapSize<16>(modes.size()); // 0xca3180 counts 16-byte x86 Resolution values
    modes.emplace_hint(it,mode);
    return true;
}
} // namespace Moho::display
