#include "ShaderPresets.h"
#include "LuaTable.h"
#include "DoScript.h"
#include "ScriptState.h"
#include "gpg/LuaChunk.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d9.h>
#include <algorithm>

namespace Moho {
namespace {
using U=uint32_t;
enum class Kind {
    Address,Filter,MaxAniso,MaxMipLevel,MipBias,
    Integer,Boolean,Blend,BlendOp,Compare,Cull,StencilOp
};
struct Field {
    const char* name;
    U state;
    Kind kind;
};

// The order is the order of field lookups in 0x4641f0. It also controls
// the order of SetSamplerState and SetRenderState at draw time.
constexpr Field samplerFields[]{
    {"UWrap",D3DSAMP_ADDRESSU,Kind::Address},
    {"VWrap",D3DSAMP_ADDRESSV,Kind::Address},
    {"WWrap",D3DSAMP_ADDRESSW,Kind::Address},
    {"MinFilter",D3DSAMP_MINFILTER,Kind::Filter},
    {"MagFilter",D3DSAMP_MAGFILTER,Kind::Filter},
    {"MipFilter",D3DSAMP_MIPFILTER,Kind::Filter},
    {"MaxAniso",D3DSAMP_MAXANISOTROPY,Kind::MaxAniso},
    {"MaxMipLevel",D3DSAMP_MAXMIPLEVEL,Kind::MaxMipLevel},
    {"MipBias",D3DSAMP_MIPMAPLODBIAS,Kind::MipBias},
    {"BorderColor",D3DSAMP_BORDERCOLOR,Kind::Integer}
};
constexpr Field renderFields[]{
    {"AlphaBlendEnable",D3DRS_ALPHABLENDENABLE,Kind::Boolean},
    {"SeparateAlphaBlendEnable",D3DRS_SEPARATEALPHABLENDENABLE,Kind::Boolean},
    {"AlphaTestEnable",D3DRS_ALPHATESTENABLE,Kind::Boolean},
    {"AlphaFunc",D3DRS_ALPHAFUNC,Kind::Compare},
    {"AlphaRef",D3DRS_ALPHAREF,Kind::Integer},
    {"SrcBlend",D3DRS_SRCBLEND,Kind::Blend},
    {"DestBlend",D3DRS_DESTBLEND,Kind::Blend},
    {"BlendOp",D3DRS_BLENDOP,Kind::BlendOp},
    {"SrcBlendAlpha",D3DRS_SRCBLENDALPHA,Kind::Blend},
    {"DestBlendAlpha",D3DRS_DESTBLENDALPHA,Kind::Blend},
    {"BlendOpAlpha",D3DRS_BLENDOPALPHA,Kind::BlendOp},
    {"CullMode",D3DRS_CULLMODE,Kind::Cull},
    {"ColorWrite",D3DRS_COLORWRITEENABLE,Kind::Integer},
    {"ZEnable",D3DRS_ZENABLE,Kind::Boolean},
    {"ZWrite",D3DRS_ZWRITEENABLE,Kind::Boolean},
    {"ZFunc",D3DRS_ZFUNC,Kind::Compare},
    {"StencilEnable",D3DRS_STENCILENABLE,Kind::Boolean},
    {"StencilWriteMask",D3DRS_STENCILWRITEMASK,Kind::Integer},
    {"StencilMask",D3DRS_STENCILMASK,Kind::Integer},
    {"StencilRef",D3DRS_STENCILREF,Kind::Integer},
    {"StencilFunc",D3DRS_STENCILFUNC,Kind::Compare},
    {"StencilFail",D3DRS_STENCILFAIL,Kind::StencilOp},
    {"StencilZFail",D3DRS_STENCILZFAIL,Kind::StencilOp},
    {"StencilPass",D3DRS_STENCILPASS,Kind::StencilOp}
};

D3DCAPS9 Caps(IDirect3DDevice9* device) {
    D3DCAPS9 caps{};
    if (device) device->GetDeviceCaps(&caps);
    return caps;
}

struct Reader {
    IDirect3DDevice9* device;
    // 0x4646d0 and 0x4647a6 test the filter bits at byte 0x3c
    // (0x278-0x23c), i.e. TextureCaps one DWORD before TextureFilterCaps.
    U textureCaps;

    U MaxAnisotropy() const { return Caps(device).MaxAnisotropy; }               // 0x461d30

    U Convert(const Field& field,const LuaArgument& arg) const {
        switch (field.kind) {
        case Kind::Integer: return U(arg.ToInteger());
        case Kind::Boolean: return arg.ToBoolean();
        // Negative inputs to these two bounds are unsigned in the game.
        case Kind::MaxAniso: return std::max(1u,std::min(MaxAnisotropy(),U(arg.ToInteger())));
        case Kind::MaxMipLevel: return std::min(13u,U(arg.ToInteger()));
        case Kind::MipBias: return U(std::clamp(arg.ToInteger(),-16,16));
        default: break;
        }
        const char* text=arg.ToString();
        const std::string name=text ? text : "";
        switch (field.kind) {
        case Kind::Address: return ParseShaderAddress(name);
        case Kind::Blend: return ParseShaderBlend(name);
        case Kind::BlendOp: return ParseShaderBlendOp(name);
        case Kind::Compare: return ParseShaderCompare(name);
        case Kind::Cull: return ParseShaderCull(name);
        case Kind::StencilOp: return ParseShaderStencilOp(name);
        case Kind::Filter: {
            U value=ParseShaderFilter(name);
            if (value==D3DTEXF_ANISOTROPIC && field.state!=D3DSAMP_MIPFILTER) {
                U required=field.state==D3DSAMP_MINFILTER ? D3DPTFILTERCAPS_MINFANISOTROPIC
                                                        : D3DPTFILTERCAPS_MAGFANISOTROPIC;
                if (!(textureCaps&required) || MaxAnisotropy()<=1) value=D3DTEXF_LINEAR;
            }
            return value;
        }
        default: return 0;
        }
    }

    template<std::size_t N>
    bool Group(const LuaObject& group,ShaderPresets::Map& output,
               const Field (&fields)[N],bool sampler) const {
        if (!LuaIsTable(group)) return false;
        for (LuaTableIterator it(group);it;++it) {
            const char* key=it.Key().PushArgument().ToString();
            std::string name=key ? key : "";
            LuaPop(it.Key().State(),1);
            if (!key || !LuaIsTable(it.Value())) return false;
            ShaderStates states;
            for (const auto& field:fields) {
                auto value=LuaRawField(it.Value(),field.name);
                if (LuaIsNil(value)) continue;
                U parsed=Convert(field,value.PushArgument());
                LuaPop(value.State(),1);
                // Only sampler entries initialize their backup word. The
                // render-state path never consumes it, so clear it here.
                states.push_back({field.state,parsed,sampler ? parsed : 0});      // 0x467740
            }
            output.emplace(std::move(name),std::move(states));                   // 0x46d600, 0x466f30
        }
        return true;
    }

    bool Read(ShaderPresets& output,const LuaObject& environment) const {
        auto presets=LuaRawField(environment,"Presets");
        if (!LuaIsTable(presets)) return false;
        return Group(LuaRawField(presets,"SamplerStates"),output.samplers,samplerFields,true)
            && Group(LuaRawField(presets,"RenderStates"),output.renderStates,renderFields,false);
    }
};
} // namespace

bool ShaderPresets::Load(IDirect3DDevice9* device,const char* path) {
    Reader reader{device,Caps(device).TextureCaps};
    ScriptState state;
    auto* L=state.Get();
    lua_newtable(L);
    LuaReference environment(L,-1);
    if (!DoScript(L,path,&environment)) return false;
    return reader.Read(*this,LuaObject(L,-1));
}

bool ShaderPresets::Load(IDirect3DDevice9* device,const char* path,std::string_view bytes) {
    Reader reader{device,Caps(device).TextureCaps};
    ScriptState state;
    auto* L=state.Get();
    lua_newtable(L);
    if (gpg::LoadLuaChunk(L,bytes,path)) return false;
    lua_pushvalue(L,-2);
    if (!lua_setfenv(L,-2) || lua_pcall(L,0,0,0)) return false;
    return reader.Read(*this,LuaObject(L,-1));
}

bool ShaderPresets::Read(IDirect3DDevice9* device,lua_State* state,int environment) {
    return Reader{device,Caps(device).TextureCaps}.Read(*this,LuaObject(state,environment));
}

void ShaderPresets::ForcePointFilter(const std::string& name) {
    auto it=samplers.find(name);
    if (it==samplers.end()) return;
    for (auto& state:it->second)
        if (state.state==D3DSAMP_MINFILTER || state.state==D3DSAMP_MAGFILTER)
            state.value=D3DTEXF_POINT;
}

} // namespace Moho
