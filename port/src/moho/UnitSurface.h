#pragma once
#include "D3DResources.h"
#include "MeshBlueprint.h"
#include "ShaderBindings.h"
#include <array>

namespace Moho {

std::pair<std::string,std::string> UnitShaderMacro(const std::string&);           // 0x9dba10

class UnitSurface;

struct UnitPrograms {
    enum Slot : unsigned { Diffuse,Normal,Mask,Utility,Ramp,Damage,Detail,Effect,Environment,
                           LightRamp,PcloudUp,PcloudDown,Shadow,FogIntel,Count };
    std::array<int,5> programs{{-1,-1,-1,-1,-1}};
    bool bound=false;
    std::array<ShaderBinding,Count> bindings{};
    void Bind(ShaderBindings&,const UnitSurface&,int program);                  // 0x9dc310
};

class UnitSurface {
public:
    enum Slot : unsigned { Diffuse,Normal,Mask,Utility,Ramp,Damage,Detail,Effect,Count };
    std::string file,technique,state;
    ShaderDefines defines;
    std::array<std::shared_ptr<ID3DTextureSheet>,Count> textures;
    // Environment cube, light ramp, upward and downward point-cloud textures.
    std::array<std::shared_ptr<ID3DTextureSheet>,4> lighting;
    std::array<std::string,Count> samplers;
    bool blend=false,alpha=false,animateUV=false;
    unsigned mode=2;
    int setOrdinal=0;
    std::array<UnitPrograms,6> passes;
    int Compile(ShaderBindings&,unsigned pass,unsigned skinning,unsigned lights,
                unsigned flags) const;                                        // 0x9dd520
    bool Ready() const;                                                       // 0x9dca10

    template<class Library>
    void Prepare(const RMeshMaterialBlueprint& material,ID3DDeviceResources& resources,
                 Library& library,ResourceWatcher* watcher=nullptr) {          // 0x9dc0b0
        UnitSurface result;
        result.Load(material,resources,watcher);
        if (result.mode>=2) {
            result.blend=library.AlphaBlend(result.state);
            result.alpha=library.AlphaTest(result.defines,result.state);
        }
        *this=std::move(result);
    }

private:
    void Load(const RMeshMaterialBlueprint&,ID3DDeviceResources&,ResourceWatcher*); // 0x9da820
};
} // namespace Moho