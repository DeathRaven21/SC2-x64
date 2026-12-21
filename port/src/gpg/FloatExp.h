#pragma once

namespace gpg {
// 0x66dcb0, 0x66dce0 and the inlined camera calculation at 0x9bedb1.
// Preserve the x87 stack result until the caller chooses float or double.
inline long double ExpX87(long double v) {
    // The x86 runtime rounds arithmetic to 53 significand bits even when
    // the host x87 control word defaults to extended precision.
    unsigned short saved;
    __asm__ volatile("fnstcw %0" : "=m"(saved));
    unsigned short precise=(saved&~0x0300u)|0x0200u;
    long double result;
    __asm__ volatile(
        "fldcw %2\n\tfldt %1\n\tfldl2e\n\tfmulp\n\t"
        "fld %%st(0)\n\tfrndint\n\tfxch %%st(1)\n\t"
        "fsub %%st(1),%%st(0)\n\tf2xm1\n\tfld1\n\tfaddp\n\t"
        "fscale\n\tfstp %%st(1)\n\tfstpt %0\n\tfldcw %3"
        : "=&m"(result) : "m"(v),"m"(precise),"m"(saved) : "st","st(1)","st(2)");
    return result;
}
} // namespace gpg