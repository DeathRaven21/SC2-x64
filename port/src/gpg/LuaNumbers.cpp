#include "gpg/LuaNumbers.h"
#include "gpg/Decimal.h"
#include "FloatText.h"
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
