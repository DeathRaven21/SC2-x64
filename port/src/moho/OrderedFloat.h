#pragma once
#include "DrawMath.h"
#include "../gpg/FloatMath.h"

namespace Moho::draw::detail {
// A fully extended leg can feed signed NaNs into a second rotation. The
// original SSE operations retain the destination operand's NaN when both
// inputs are NaNs. C++ permits commuting + and *, which can swap the signs.
struct OrderedFloat {
    float value;
    explicit OrderedFloat(float x) : value(x) {}
    operator float() const { return value; }

    friend OrderedFloat operator*(OrderedFloat x,OrderedFloat y) {
        return OrderedFloat(std::isnan(x.value) ? gpg::LoadX87(x.value) :
                            std::isnan(y.value) ? gpg::LoadX87(y.value) : x.value*y.value);
    }
    friend OrderedFloat operator+(OrderedFloat x,OrderedFloat y) {
        return OrderedFloat(std::isnan(x.value) ? gpg::LoadX87(x.value) :
                            std::isnan(y.value) ? gpg::LoadX87(y.value) : x.value+y.value);
    }
    friend OrderedFloat operator-(OrderedFloat x,OrderedFloat y) {
        return OrderedFloat(std::isnan(x.value) ? gpg::LoadX87(x.value) :
                            std::isnan(y.value) ? gpg::LoadX87(y.value) : x.value-y.value);
    }
};

inline bool HasNaN(const Rotation& q) {
    return std::isnan(q.w) || std::isnan(q.x) || std::isnan(q.y) || std::isnan(q.z);
}

template<class F> struct Components {
    F w,x,y,z;
    explicit Components(const Rotation& q) : w(q.w),x(q.x),y(q.y),z(q.z) {}
};
} // namespace Moho::draw::detail
