#pragma once
#include <string>

namespace gpg { class Stream; }

namespace Moho {

std::string ReadShaderString(gpg::Stream&);                                    // 0x45df50
struct ShaderNameLess {
    bool operator()(const std::string&,const std::string&) const;             // 0x45dff0
};

// Return the native D3D9 state values, including this game's per-state defaults.
unsigned ParseShaderAddress(const std::string&);                               // 0x45ec80
unsigned ParseShaderFilter(const std::string&);                                // 0x45ed40
unsigned ParseShaderBlend(const std::string&);                                 // 0x45ede0
unsigned ParseShaderBlendOp(const std::string&);                               // 0x45efd0
unsigned ParseShaderCompare(const std::string&);                               // 0x45f090
unsigned ParseShaderCull(const std::string&);                                  // 0x45f1c0
unsigned ParseShaderStencilOp(const std::string&);                             // 0x45f230

} // namespace Moho
