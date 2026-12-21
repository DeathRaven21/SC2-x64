// Field layout of the two native rectangle types at 0xb6fe20..0xb70570.
#pragma once

namespace gpg {
template<class T> struct Rect2 {
    T x0, y0, x1, y1;
};
using Rect2i = Rect2<int>;
using Rect2f = Rect2<float>;
static_assert(sizeof(Rect2i) == 16 && sizeof(Rect2f) == 16);
} // namespace gpg
