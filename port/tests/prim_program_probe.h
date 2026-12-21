#pragma once
#include "../src/moho/ShaderBindings.h"
#include "prim_program_fixture.h"

namespace program_test {
struct Shaders : Moho::ShaderBindings {
    Moho::ShaderStates samplers[4]{{{11,0,0}},{{12,0,0}},{{13,0,0}},{{14,0,0}}};
    int GetProgram(const std::string& path,const std::string& shader,
                   const Moho::ShaderDefines& defs,const std::string& state,
                   unsigned type,bool a,bool b) override {
        for (auto& d:defs) std::printf("{%s=%s}",d.first.c_str(),d.second.c_str());
        return Compile(path.c_str(),shader.c_str(),state.c_str(),type,a,b);
    }
    Moho::ShaderBinding GetBinding(int id,const std::string& name,const std::string& sampler) override {
        auto i=Unit(id,name.c_str(),sampler.c_str());
        return {stages+i,samplers+i};
    }
};
} // namespace program_test
