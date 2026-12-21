#pragma once
#include "EffectD3D.h"
#include <iosfwd>
#include <windows.h>
#include <d3dx9.h>
#include <d3d10.h>

struct ID3DX10ThreadPump;

namespace gpg::gal {

struct EffectCalls9 {
    decltype(&D3DXCreateEffectCompiler) compiler = D3DXCreateEffectCompiler;
    decltype(&D3DXCreateEffect) create = D3DXCreateEffect;
    // Optional output stream provider. The default opens compiledPath in binary mode.
    std::unique_ptr<std::ostream> (*open)(const char*) = nullptr;
};

// The unversioned d3dx10.dll selected by the game exports the older
// twelve-argument D3DX10CreateEffectFromMemory entry point.
using CreateEffectFromMemory10 = HRESULT (WINAPI*)(
    const void*, size_t, const char*, const D3D10_SHADER_MACRO*, ID3D10Include*,
    UINT, UINT, ID3D10Device*, ID3D10EffectPool*, ID3DX10ThreadPump*, ID3D10Effect**, ID3D10Blob**);
struct EffectCalls10 {
    CreateEffectFromMemory10 create;
};

std::shared_ptr<EffectD3D9> CreateEffect9(IDirect3DDevice9*, ID3DXEffectStateManager*,
    const EffectContext&, EffectCalls9 = {}, const std::shared_ptr<EffectDeviceHooks>& = {});
std::shared_ptr<EffectD3D10> CreateEffect10(ID3D10Device*, const EffectContext&,
    EffectCalls10, const std::shared_ptr<EffectDeviceHooks>& = {});

} // namespace gpg::gal
