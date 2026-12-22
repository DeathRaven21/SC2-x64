#pragma once
namespace gpg {

// Classic CRT decimal conversion used by the game's strtod and atof.
// The optional pointer receives the first unconsumed byte.
double STR_Strtod(const char* text,char** end=nullptr);
// Unlike strtod, atof preserves the sign on underflow to zero.
double STR_Atof(const char* text);

// The first 18 magnitude digits of a finite binary32 value before CRT
// rounding. Returns the base-10 exponent of the leading digit.
int STR_FloatDigits(float value,char (&digits)[18]);                            // 0xf3e796

} // namespace gpg
