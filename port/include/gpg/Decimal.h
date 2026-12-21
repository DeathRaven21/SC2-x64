#pragma once
namespace gpg {

// Classic CRT decimal conversion used by the game's strtod and atof.
// The optional pointer receives the first unconsumed byte.
double STR_Strtod(const char* text,char** end=nullptr);
// Unlike strtod, atof preserves the sign on underflow to zero.
double STR_Atof(const char* text);

} // namespace gpg
