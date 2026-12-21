#include "gpg/EffectFactory.h"
#include <fstream>

namespace gpg::gal {
namespace {

template<class T>
void Release(T*& p) {
    if (p) p->Release();
    p = nullptr;
}

template<class Macro>
std::vector<Macro> Macros(const EffectContext& c) {
    std::vector<Macro> result;
    if (!c.macros.empty()) {
        result.reserve(c.macros.size()+1);
        for (const auto& m : c.macros)
            result.push_back({m.name.c_str(),m.definition.c_str()});
        result.push_back({nullptr,nullptr});
    }
    return result;
}

// The diagnostic is copied into a local string and discarded in both
// original functions. There is no logging or error propagation here.
template<class Buffer>
void ReadError(Buffer* buffer) {
    const char* p = buffer ? static_cast<const char*>(buffer->GetBufferPointer()) : nullptr;
    std::string message(p ? p : "unknown error");                         // 0x13a70c8
}

struct Outputs9 {
    ID3DXEffectCompiler* compiler = nullptr;
    ID3DXBuffer* code = nullptr;
    ID3DXEffect* effect = nullptr;
    ID3DXBuffer* errors = nullptr;
    ~Outputs9() {                                                         // 0xb9f52b
        Release(compiler);
        Release(code);
        Release(effect);
        Release(errors);
    }
};

struct Outputs10 {
    ID3D10Blob* errors = nullptr;
    ID3D10Effect* effect = nullptr;
    ~Outputs10() {
        Release(errors);
        Release(effect);
    }
};

// 0xb9f8e0. The original invokes sputn even for an empty block.
// Native ostream::write can skip that virtual call when size is zero.
void WriteBinary(std::ostream& stream, const char* data, std::streamsize size) {
    std::ostream::sentry guard(stream);
    if (guard) {
        try {
            if (stream.rdbuf()->sputn(data,size) == size) return;
        } catch (...) {                                                   // 0xb9f950
            if (stream.exceptions() & std::ios::badbit) throw;
        }
    }
    stream.setstate(std::ios::badbit);                                    // 0xb9f984
}

// 0xb9f6fa..0xb9f80b. Failure to open or write the binary
// still leaves a usable effect. Close the stream before releasing code.
void SaveBinary(const EffectCalls9& calls, const char* path, ID3DXBuffer* code) {
    std::unique_ptr<std::ostream> file;
    if (calls.open) file = calls.open(path);
    else file = std::make_unique<std::ofstream>(path,std::ios::binary);
    if (!file || !*file) return;
    auto size = code->GetBufferSize();
    WriteBinary(*file,static_cast<const char*>(code->GetBufferPointer()),size);
}

} // namespace

// 0xb9bda0, 0xb9f3c0. The device's +0x10 callback also precedes texture access.
std::shared_ptr<EffectD3D9> CreateEffect9(IDirect3DDevice9* device, ID3DXEffectStateManager* manager,
        const EffectContext& c, EffectCalls9 calls, const std::shared_ptr<EffectDeviceHooks>& hooks) {
    if (hooks) hooks->BeforeTexture();
    auto* pool = c.pool ? static_cast<EffectPoolD3D9*>(c.pool)->Native() : nullptr;
    auto macros = Macros<D3DXMACRO>(c);
    const auto* defines = macros.empty() ? nullptr : macros.data();

    Outputs9 out;
    if (FAILED(calls.compiler(c.bytes.mBegin,UINT(c.bytes.Size()),defines,nullptr,0x10001,
                              &out.compiler,&out.errors))) {
        ReadError(out.errors);
        return {};
    }
    Release(out.errors);
    if (FAILED(out.compiler->CompileEffect(1,&out.code,&out.errors))) {
        ReadError(out.errors);
        return {};
    }
    Release(out.errors);
    Release(out.compiler);

    auto size = out.code->GetBufferSize();
    auto data = out.code->GetBufferPointer();
    if (FAILED(calls.create(device,data,size,defines,nullptr,1,pool,&out.effect,&out.errors))) {
        ReadError(out.errors);
        return {};
    }
    Release(out.errors);
    if (FAILED(out.effect->SetStateManager(manager))) return {};
    SaveBinary(calls,c.compiledPath.c_str(),out.code);
    Release(out.code);
    auto result = std::make_shared<EffectD3D9>(c,out.effect,hooks);
    out.effect = nullptr;
    return result;
}

// 0xbb0620. Only the local copy receives the twenty built-in macros.
// Keep the caller's ordering and any duplicate names.
std::shared_ptr<EffectD3D10> CreateEffect10(ID3D10Device* device, const EffectContext& c,
        EffectCalls10 calls, const std::shared_ptr<EffectDeviceHooks>& hooks) {
    Outputs10 out;
    {
        EffectContext temp(c);
        static constexpr D3D10_SHADER_MACRO extra[]{                        // 0xbb0655..0xbb0933
            {"technique","technique10"}, {"VERSION","DIRECT3D10"},
            {"vs_1_1","vs_4_0"}, {"vs_1_3","vs_4_0"}, {"vs_1_4","vs_4_0"},
            {"vs_2_0","vs_4_0"}, {"vs_3_0","vs_4_0"},
            {"ps_1_1","ps_4_0"}, {"ps_1_3","ps_4_0"}, {"ps_1_4","ps_4_0"},
            {"ps_2_0","ps_4_0"}, {"ps_2_a","ps_4_0"}, {"ps_2_b","ps_4_0"}, {"ps_3_0","ps_4_0"},
            {"MipFilter","Filter"}, {"MinFilter","Filter"}, {"MagFilter","Filter"},
            {"NONE","MIN_MAG_MIP_POINT"}, {"LINEAR","MIN_MAG_MIP_LINEAR"}, {"POINT","MIN_MAG_MIP_POINT"}
        };
        for (const auto& m : extra) temp.AddMacro(m.Name,m.Definition);
        auto macros = Macros<D3D10_SHADER_MACRO>(temp);
        if (c.source==2) {
            HRESULT hr = calls.create(c.bytes.mBegin,c.bytes.Size(),nullptr,macros.data(),nullptr,
                                      0x1000,0,device,nullptr,nullptr,&out.effect,&out.errors);
            if (FAILED(hr)) ReadError(out.errors);
            Release(out.errors);
            if (FAILED(hr)) Release(out.effect);
        }
    }
    // D3D10 wraps a null native handle even for a failed compilation.
    auto result = std::make_shared<EffectD3D10>(c,out.effect,hooks);
    out.effect = nullptr;
    return result;
}

} // namespace gpg::gal
