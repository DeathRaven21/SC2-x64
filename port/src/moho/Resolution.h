#pragma once
#include "gpg/Display.h"

namespace Moho {
// The display settings menu uses two strings for each adapter mode.
// Only the comma-separated value is parsed when settings are restored.
struct Resolution {
    gpg::gal::DisplayMode mode{};
    explicit Resolution(gpg::gal::DisplayMode value={}):mode(value) {}         // 0xc99460
    explicit Resolution(const std::string& value) { Parse(value); }            // 0xc99480
    virtual ~Resolution()=default;                                             // 0xc994a0, 0xc99810
    std::string Label() const;                                                 // 0xc994b0
    std::string Value() const;                                                 // 0xc995a0
    void Parse(const std::string&);                                            // 0xc99670
};
} // namespace Moho
