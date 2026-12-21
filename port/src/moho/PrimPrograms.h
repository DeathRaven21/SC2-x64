#pragma once
#include "ShaderBindings.h"
#include <array>
#include <map>

namespace Moho {

class PrimPrograms {
public:
    using Bindings=std::array<ShaderBinding,4>;
    struct Technique {
        ShaderDefines defines;
        std::string state,sampler;
        int program=-1;
        Bindings bindings{};
    };

    explicit PrimPrograms(ShaderBindings&);
    void Select(const char* name);
    const auto& Techniques() const { return mTechniques; }
    const std::string& Name() const { return mName; }
    int Program() const { return mProgram; }
    const Bindings& Current() const { return mBindings; }

private:
    ShaderBindings& mShaders;
    std::map<std::string,Technique,std::less<>> mTechniques;
    std::string mName;
    int mProgram=-1;
    Bindings mBindings{};
};

} // namespace Moho
