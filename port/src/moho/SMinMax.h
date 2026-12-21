#pragma once

namespace Moho {

template <class T> struct SMinMax {
    T mMin;
    T mMax;
};

// Installs the float and unsigned 32-bit specializations.
void MINMAX_RegisterReflection();

} // namespace Moho
