#pragma once
#include "EffectFactory.h"
#include "ImageTransfer.h"

namespace gpg::gal {

// The unversioned D3DX10 used in SC2 differs from the later SDK ABI.
struct ModuleCalls10 {
    HMODULE (WINAPI* load)(const char*) = LoadSystemLibrary;
    decltype(&GetProcAddress) symbol = GetProcAddress;
    decltype(&FreeLibrary) unload = FreeLibrary;

    static HMODULE WINAPI LoadSystemLibrary(const char*);
};

class RuntimeD3D10 {
    ModuleCalls10 calls_;
    HMODULE core_ = nullptr, extension_ = nullptr, dxgi_ = nullptr;
    decltype(&D3D10CreateDevice) create_ = nullptr;
    decltype(&CreateDXGIFactory) factory_ = nullptr;
public:
    EffectCalls10 effects{};
    DecodeTexture10 decode = nullptr;
    ImageExport10 images{};

    explicit RuntimeD3D10(ModuleCalls10 api = {}) : calls_(api) {}
    RuntimeD3D10(const RuntimeD3D10&) = delete;
    RuntimeD3D10& operator=(const RuntimeD3D10&) = delete;
    ~RuntimeD3D10() { Reset(); }
    bool Load();
    void Reset();
    HRESULT CreateFactory(IDXGIFactory** out) const;
    HRESULT CreateDevice(IDXGIAdapter*, ID3D10Device** out) const;
};

class BuiltinEffects10 {
    ID3D10Effect* layouts_ = nullptr;
    Blit10 blit_{};
public:
    // Set once during player startup, before creating a graphics device.
    static void SetGameDirectory(const wchar_t* path);
    BuiltinEffects10() = default;
    BuiltinEffects10(const BuiltinEffects10&) = delete;
    BuiltinEffects10& operator=(const BuiltinEffects10&) = delete;
    ~BuiltinEffects10() { Reset(); }
    bool Initialize(ID3D10Device*, EffectCalls10);
    void Reset();
    ID3D10Effect* Layouts() const { return layouts_; }
    const Blit10& Blit() const { return blit_; }
};

} // namespace gpg::gal
