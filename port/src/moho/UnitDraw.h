#pragma once
#include "UnitApply.h"
#include "MeshMaterial.h"
#include "UnitStreams.h"
#include "gpg/Renderer.h"

namespace Moho {
class ShaderPrograms;

namespace draw {
struct UnitLighting {
    std::array<std::shared_ptr<ID3DTextureSheet>,4> textures;
    bool Load(ID3DDeviceResources&,const std::string& mapDirectory);
};

struct UnitColors {
    gpg::Vector4 primary{1,1,1,1},secondary{1,1,1,1};
    void Apply(ShaderPrograms&) const;
};

// One group shares the mesh, team, material set and level of detail. Retain
// its six sets of dynamic streams across frames while the group stays visible.
class UnitDraw {
    using Renderer=gpg::gal::Renderer;
    std::shared_ptr<RScmResource> mesh;
    UnitStreams streams;
    MeshMaterialSets materials;
    std::vector<const RMeshMaterialBlueprint*> sources;
    std::vector<bool> animateUV;
    int skinning=0;
    unsigned lightCount=0;
    bool Matches(const UserMesh&,const RMeshMaterialBlueprint*) const;
    bool DrawSections(Renderer&,ShaderPrograms&,const UnitInputs&,int blendFilter,unsigned& draws);
public:
    bool Prepare(Renderer&,ShaderPrograms&,ID3DDeviceResources&,const UnitLighting&,
                 const std::vector<const UserMesh*>& group,unsigned lights=0);
    // A preview supplies a single color material for all geometry sections.
    bool Prepare(Renderer&,ShaderPrograms&,ID3DDeviceResources&,const UnitLighting&,
                 const std::vector<const UserMesh*>& group,unsigned lights,
                 const RMeshMaterialBlueprint* replacement);
    bool Ready() const;
    void PendingTextures(std::vector<std::shared_ptr<ID3DTextureSheet>>&) const;
    void ResetStreams(bool release) {
        if (release) streams=UnitStreams{};                                    // 0x9dfee0
        else streams.Reset();                                                  // 0x9dff60
    }
    bool DrawAll(Renderer&,ShaderPrograms&,const UnitInputs&,unsigned& draws);
    bool Draw(Renderer&,ShaderPrograms&,const UnitInputs&,bool blended,unsigned& draws);
};

} // namespace draw
} // namespace Moho