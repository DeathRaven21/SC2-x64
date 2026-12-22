#pragma once
#include "gpg/Geometry.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace Moho {

struct ShaderState {
    std::uint32_t state,value,extra;
};
using ShaderDefines=std::vector<std::pair<std::string,std::string>>;
using ShaderStates=std::vector<ShaderState>;

inline void PopShaderDefine(ShaderDefines& values) {                           // 0x9fd000
    if (!values.empty()) values.pop_back();
}

// The library owns the stage and sampler lists for the lifetime of the
// returned binding. An absent binding does not modify the pipeline.
struct ShaderBinding {
    const std::vector<std::uint32_t>* stages=nullptr;
    const ShaderStates* sampler=nullptr;
};

struct ShaderBindings {
    virtual ~ShaderBindings()=default;
    virtual int GetProgram(const std::string&,const std::string&,const ShaderDefines&,
                           const std::string&,unsigned,bool,bool) { return -1; } // 0x460900
    virtual ShaderBinding GetBinding(int,const std::string&,const std::string&) {
        return {};                                                               // 0x460f20
    }
    virtual void SetProgram(int) {}                                              // 0x4612a0
    virtual void SetSampler(std::uint32_t,const ShaderStates*) {}                 // 0x4613e0
    virtual void SetViewProjection(const gpg::Matrix4&) {}                      // 0x45fa00, 0x1527b60
};

} // namespace Moho
