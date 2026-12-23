#include "gpg/RuntimeD3D10.h"
#include <type_traits>
#include <filesystem>
#include <fstream>
#include <wincrypt.h>

namespace gpg::gal {
namespace {
namespace fs=std::filesystem;
fs::path gameDirectory;

fs::path LocalGame() {
    if (!gameDirectory.empty()) return gameDirectory;
    // Standalone graphics tests live under <checkout>/port/build.
    std::wstring executable(32768,0);
    DWORD length=GetModuleFileNameW(nullptr,executable.data(),DWORD(executable.size()));
    if (!length || length>=executable.size()) return {};
    executable.resize(length);
    auto build=fs::path(executable).parent_path();
    return build.parent_path().parent_path().parent_path()/L"SC2 Game Copy";
}

// Only read the two verified effect strings. Never load the PC executable
// as a module or include its data in a redistributable player.
template<std::size_t N>
bool ReadEffect(std::ifstream& file,std::streamoff offset,char (&text)[N],const char (&expected)[65]) {
    file.seekg(offset);
    if (!file.read(text,N) || text[N-1]!=0) return false;
    HCRYPTPROV provider{};
    HCRYPTHASH hash{};
    BYTE bytes[32];
    DWORD count=sizeof bytes;
    bool ok=CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) &&
            CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) &&
            CryptHashData(hash,reinterpret_cast<const BYTE*>(text),DWORD(N),0) &&
            CryptGetHashParam(hash,HP_HASHVAL,bytes,&count,0) && count==sizeof bytes;
    if (hash) CryptDestroyHash(hash);
    if (provider) CryptReleaseContext(provider,0);
    if (!ok) return false;
    constexpr char hex[]="0123456789abcdef";
    for (std::size_t i=0;i<sizeof bytes;++i)
        if (hex[bytes[i]>>4]!=expected[i*2] || hex[bytes[i]&15]!=expected[i*2+1]) return false;
    return true;
}

template<class T>
void Release(T*& p) {
    if (p) p->Release();
    p=nullptr;
}
}

HMODULE WINAPI ModuleCalls10::LoadSystemLibrary(const char* name) {
    return LoadLibraryExA(name,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
}

bool RuntimeD3D10::Load() { // 0xbb2580
    Reset();
    auto lookup = [this](auto& fn,HMODULE lib,const char* name) {
        using F = std::remove_reference_t<decltype(fn)>;
        if (lib) fn = reinterpret_cast<F>(calls_.symbol(lib,name));
    };
    core_=calls_.load("d3d10.dll");
    lookup(create_,core_,"D3D10CreateDevice");
    lookup(images.create,core_,"D3D10CreateBlob");
    extension_=calls_.load("d3dx10.dll");
    lookup(effects.create,extension_,"D3DX10CreateEffectFromMemory");
    lookup(decode,extension_,"D3DX10CreateTextureFromMemory");
    lookup(images.write,extension_,"D3DX10SaveTextureToFileA");
    lookup(images.memory,extension_,"D3DX10SaveTextureToMemory");
    dxgi_=calls_.load("dxgi.dll");
    lookup(factory_,dxgi_,"CreateDXGIFactory");
    if (create_ && images.create && effects.create && decode && images.write && images.memory && factory_)
        return true;
    Reset();
    return false;
}

void RuntimeD3D10::Reset() { // 0xbb04f0..0xbb057f
    if (dxgi_) calls_.unload(dxgi_);
    if (extension_) calls_.unload(extension_);
    if (core_) calls_.unload(core_);
    dxgi_=extension_=core_=nullptr;
    factory_=nullptr;
    create_=nullptr;
    effects={};
    decode=nullptr;
    images={};
}

HRESULT RuntimeD3D10::CreateFactory(IDXGIFactory** out) const {
    constexpr GUID id{0x7b7166ec,0x21c7,0x44ae,{0xb2,0x1a,0xc9,0xae,0x32,0x1a,0xe3,0x69}};
    return factory_(id,reinterpret_cast<void**>(out));
}
HRESULT RuntimeD3D10::CreateDevice(IDXGIAdapter* adapter, ID3D10Device** out) const {
    return create_(adapter,D3D10_DRIVER_TYPE_HARDWARE,nullptr,0,D3D10_SDK_VERSION,out);
}

void BuiltinEffects10::Reset() {
    Release(layouts_);
    Release(blit_.effect);
    blit_.technique=nullptr; // borrowed
    Release(blit_.vertices);
    Release(blit_.layout);
}

void BuiltinEffects10::SetGameDirectory(const wchar_t* path) {
    gameDirectory=path;
}

bool BuiltinEffects10::Initialize(ID3D10Device* device, EffectCalls10 fx) {
    Reset();
    auto game=LocalGame();
    if (game.empty()) return false;
    std::ifstream file(game/L"bin"/L"SupremeCommander2.exe",std::ios::binary);
    char layoutsHlsl[7789],blitHlsl[1041];
    if (!file ||
        !ReadEffect(file,0x111c938,layoutsHlsl,"b5d9d028b9bb6f2fc01b547823e530c9cce2050d54acd723e3d1868ad1cfb637") ||
        !ReadEffect(file,0x111e7a8,blitHlsl,"71d985fc76693293b1dfc31f55943ffe4417834b9250b013d31448decc122d17"))
        return false;
    auto compile = [&](const auto& text,ID3D10Effect** out) {
        return SUCCEEDED(fx.create(text,sizeof text,nullptr,nullptr,nullptr,0x800,0,
                                   device,nullptr,nullptr,out,nullptr)) && *out;
    };
    // 0xbb020f. One technique per vertex format (including the empty one).
    if (!compile(layoutsHlsl,&layouts_)) return false;

    // 0xbb35b0. The RTT technique is used by ImageTransfer10::DrawBlit.
    if (!compile(blitHlsl,&blit_.effect)) return false;
    blit_.technique=blit_.effect->GetTechniqueByName("RTT");
    if (!blit_.technique) return false;
    const float vertices[4][5] = {
        {-1,-1,0,0,1}, {-1,1,0,0,0}, {1,-1,0,1,1}, {1,1,0,1,0}
    };
    D3D10_BUFFER_DESC desc{};
    desc.ByteWidth=sizeof vertices;
    desc.Usage=D3D10_USAGE_IMMUTABLE;
    desc.BindFlags=D3D10_BIND_VERTEX_BUFFER;
    D3D10_SUBRESOURCE_DATA data{vertices,0,0};
    device->CreateBuffer(&desc,&data,&blit_.vertices);
    constexpr D3D10_INPUT_ELEMENT_DESC inputs[]{
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D10_INPUT_PER_VERTEX_DATA,0},
        {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,12,D3D10_INPUT_PER_VERTEX_DATA,0}
    };
    auto* pass=blit_.technique->GetPassByIndex(0);
    if (!pass) return false;
    D3D10_PASS_DESC signature{};
    pass->GetDesc(&signature);
    device->CreateInputLayout(inputs,2,signature.pIAInputSignature,signature.IAInputSignatureSize,&blit_.layout);
    return blit_.vertices && blit_.layout;
}

} // namespace gpg::gal
