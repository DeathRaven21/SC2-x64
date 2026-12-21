#pragma once

namespace gpg {

// The three binary32 formats used by default text archives, Lua's number
// coercion and reflected float fields. Space for a sign, 39 integral digits,
// decimal point, six fractional digits and a terminator.
enum class FloatFormat { General6, General14, Fixed6 };
struct FloatText {
    char data[64];
    FloatText(float value, FloatFormat format);
};

} // namespace gpg
