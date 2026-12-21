#include "ShaderParser.h"
#include "gpg/CStringLess.h"
#include "gpg/Stream.h"
#include <d3d9.h>

namespace Moho {

std::string ReadShaderString(gpg::Stream& stream) {
    return stream.ReadCString();
}

bool ShaderNameLess::operator()(const std::string& lhs,const std::string& rhs) const {
    return gpg::CStringLessNoCase{}(lhs.c_str(),rhs.c_str());
}

namespace {
struct StateValue { const char* name; unsigned value; };
template<std::size_t N>
unsigned Parse(const std::string& text,const StateValue (&values)[N],unsigned fallback) {
    for (const auto& entry:values)
        if (!_stricmp(text.c_str(),entry.name)) return entry.value;
    return fallback;
}
}

unsigned ParseShaderAddress(const std::string& text) {
    static constexpr StateValue values[]{
        {"wrap",D3DTADDRESS_WRAP}, {"mirror",D3DTADDRESS_MIRROR}, {"clamp",D3DTADDRESS_CLAMP},
        {"border",D3DTADDRESS_BORDER}, {"mirroronce",D3DTADDRESS_MIRRORONCE}
    };
    return Parse(text,values,D3DTADDRESS_WRAP);
}

unsigned ParseShaderFilter(const std::string& text) {
    static constexpr StateValue values[]{
        {"none",D3DTEXF_NONE}, {"point",D3DTEXF_POINT}, {"linear",D3DTEXF_LINEAR},
        {"anisotropic",D3DTEXF_ANISOTROPIC}
    };
    return Parse(text,values,D3DTEXF_LINEAR);
}

unsigned ParseShaderBlend(const std::string& text) {
    static constexpr StateValue values[]{
        {"ZERO",D3DBLEND_ZERO}, {"ONE",D3DBLEND_ONE},
        {"SRCCOLOR",D3DBLEND_SRCCOLOR}, {"INVSRCCOLOR",D3DBLEND_INVSRCCOLOR},
        {"SRCALPHA",D3DBLEND_SRCALPHA}, {"INVSRCALPHA",D3DBLEND_INVSRCALPHA},
        {"DESTALPHA",D3DBLEND_DESTALPHA}, {"INVDESTALPHA",D3DBLEND_INVDESTALPHA},
        {"DESTCOLOR",D3DBLEND_DESTCOLOR}, {"INVDESTCOLOR",D3DBLEND_INVDESTCOLOR},
        {"SRCALPHASAT",D3DBLEND_SRCALPHASAT}, {"BLENDFACTOR",D3DBLEND_BLENDFACTOR},
        {"INVBLENDFACTOR",D3DBLEND_INVBLENDFACTOR}
    };
    return Parse(text,values,D3DBLEND_ONE);
}

unsigned ParseShaderBlendOp(const std::string& text) {
    static constexpr StateValue values[]{
        {"ADD",D3DBLENDOP_ADD}, {"SUBTRACT",D3DBLENDOP_SUBTRACT},
        {"REVSUBTRACT",D3DBLENDOP_REVSUBTRACT}, {"MIN",D3DBLENDOP_MIN}, {"MAX",D3DBLENDOP_MAX}
    };
    return Parse(text,values,D3DBLENDOP_ADD);
}

unsigned ParseShaderCompare(const std::string& text) {
    static constexpr StateValue values[]{
        {"never",D3DCMP_NEVER}, {"less",D3DCMP_LESS}, {"equal",D3DCMP_EQUAL},
        {"lessequal",D3DCMP_LESSEQUAL}, {"greater",D3DCMP_GREATER}, {"notequal",D3DCMP_NOTEQUAL},
        {"greaterequal",D3DCMP_GREATEREQUAL}, {"always",D3DCMP_ALWAYS}
    };
    return Parse(text,values,D3DCMP_GREATER);
}

unsigned ParseShaderCull(const std::string& text) {
    static constexpr StateValue values[]{
        {"none",D3DCULL_NONE}, {"cw",D3DCULL_CW}, {"ccw",D3DCULL_CCW}
    };
    return Parse(text,values,D3DCULL_CCW);
}

unsigned ParseShaderStencilOp(const std::string& text) {
    static constexpr StateValue values[]{
        {"keep",D3DSTENCILOP_KEEP}, {"zero",D3DSTENCILOP_ZERO}, {"replace",D3DSTENCILOP_REPLACE},
        {"incrsat",D3DSTENCILOP_INCRSAT}, {"decrsat",D3DSTENCILOP_DECRSAT},
        {"invert",D3DSTENCILOP_INVERT}, {"incr",D3DSTENCILOP_INCR}, {"decr",D3DSTENCILOP_DECR}
    };
    return Parse(text,values,D3DSTENCILOP_KEEP);
}

} // namespace Moho
