#include "gpg/LuaNumbers.h"
#include "gpg/Decimal.h"
#include "FloatText.h"
#include "../moho/SimPrecision.h"
#include <cmath>
#include <cerrno>
#include <cstdint>
#include <cstring>

namespace {
bool Space(char c) { return c==' ' || (c>='\t' && c<='\r'); }

// 0xf0f852 with base 16. x86 uses the low *signed* word for FILD, even
// though strtoul itself saturates to UINT32_MAX on overflow.
float Hex(const char* text, char** end) {
    const char* p=text;
    while (Space(*p)) ++p;
    const bool negative=*p=='-';
    if (*p=='-' || *p=='+') ++p;
    if (p[0]=='0' && (p[1]=='x' || p[1]=='X')) p+=2;
    const char* first=p;
    std::uint32_t bits=0;
    bool overflow=false;
    for (;;++p) {
        std::uint32_t d;
        if (*p>='0' && *p<='9') d=*p-'0';
        else if (*p>='a' && *p<='f') d=*p-'a'+10;
        else if (*p>='A' && *p<='F') d=*p-'A'+10;
        else break;
        overflow=overflow || bits>0x0fffffffu;
        bits=(bits<<4)|d;
    }
    *end=const_cast<char*>(p==first ? text : p);
    if (overflow) { errno=ERANGE; return -1.f; }
    if (negative) bits=0u-bits;
    return static_cast<float>(static_cast<std::int32_t>(bits));
}
}

// 0xed5650. The number must consume the entire Lua string, including any
// embedded zero bytes. A failed conversion leaves the Lua operand a string.
extern "C" int sc2_lua_parse(const char* text, size_t size, float* value) {
    char* end;
    *value=static_cast<float>(gpg::STR_Strtod(text,&end));
    if (end==text) return 0;
    if (*end=='x' || *end=='X') *value=Hex(text,&end);
    while (Space(*end)) ++end;
    return end==text+size;
}

// 0xecfa50 and 0xecabd0 both pass a promoted float through %0.14g.
extern "C" void sc2_lua_format(char* out, float value) {
    gpg::FloatText text(value,gpg::FloatFormat::General14);
    std::memcpy(out,text.data,std::strlen(text.data)+1);
}

// The PC float power helper (0x499490) is shared by the Lua operator and
// math.pow. The sim worker rounds the fractional log and the reconstructed
// mantissa to 24 bits. Even raising a coordinate to 2 can differ from x*x.
extern "C" float sc2_lua_pow(float base,float exponent) {
    if (!Moho::SimPrecision::Single() || base==0 || !std::isfinite(base) ||
        !std::isfinite(exponent) || (base<0 && std::trunc(exponent)!=exponent))
        return float(std::pow(double(base),double(exponent)));
    const float magnitude=std::abs(base);
    float result;
#if defined(__i386__) || defined(__x86_64__)
    // Keep the control word change and its restoration inside one block.
    // No change to SSE precision or to subsequent camera and UI work.
    unsigned short saved;
    constexpr unsigned short single=0x007f;
    __asm__ volatile(
        "fnstcw %1\n\tfldcw %4\n\t"
        "flds %3\n\tflds %2\n\tfyl2x\n\t"
        "fld %%st(0)\n\tfrndint\n\tfxch %%st(1)\n\t"
        "fsub %%st(1), %%st(0)\n\tf2xm1\n\tfld1\n\tfaddp\n\t"
        "fscale\n\tfstp %%st(1)\n\tfstps %0\n\tfldcw %1"
        : "=&m"(result),"=&m"(saved)
        : "m"(magnitude),"m"(exponent),"m"(single)
        : "st","st(1)","st(2)");
#else
    const double power=std::log2(double(magnitude))*double(exponent);
    if (power>128 || power<-151) return float(std::pow(double(base),double(exponent)));
    const double whole=std::nearbyint(power);
    const float mantissa=float(std::exp2(double(float(power-whole))));
    result=std::ldexp(mantissa,int(whole));
#endif
    return base<0 && std::fmod(exponent,2.f)!=0 ? -result : result;
}
