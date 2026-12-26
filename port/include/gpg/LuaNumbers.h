#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Lua's number coercion uses an explicit byte count and an additional
// trailing NUL. The result buffer for the reverse conversion needs 32 bytes.
int sc2_lua_parse(const char* text, size_t size, float* value);
void sc2_lua_format(char* out, float value);
float sc2_lua_pow(float base, float exponent);
// Format one validated Lua floating conversion, including flags and padding.
int sc2_lua_float_item(char* out, size_t capacity, const char* form, float value);

#ifdef __cplusplus
}
#endif
