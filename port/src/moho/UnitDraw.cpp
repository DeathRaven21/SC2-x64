#include "UnitDraw.h"
#include "MeshRenderer.h"
#include "Disk.h"
#include "UnitBatches.h"
#include "ShaderPrograms.h"
#include "gpg/VertexFormat.h"

namespace Moho::draw {
bool UnitLighting::Load(ID3DDeviceResources& resources,const std::string& mapDirectory) {
    auto load=[&](const char* name) { return resources.LoadTexture(name,nullptr,false); };
    if (auto* files=DISK_GetFileSystem()) {
        auto folder=mapDirectory;
        if (!folder.empty() && folder.back()!='/' && folder.back()!='\\') folder+='/';
        folder+="lighting/";
        auto& renderer=MeshRenderer::Get();
        renderer.SetLighting(*files,{"/textures/environment/defaultenvcube.dds",
                                     "/textures/lights/Default_Light_Ramp.dds",
                                     folder+"pcloud_up.dds",folder+"pcloud_down.dds"});
        for (std::size_t i=0;i<textures.size();++i) textures[i]=load(renderer.Lighting()[i].c_str());
        return std::all_of(textures.begin(),textures.end(),[](const auto& t) {return bool(t);});
    }
    // Some standalone device hosts load directly without a mounted game VFS.
    auto cloud=[&](const char* name) {
        if (!mapDirectory.empty()) {
            auto t=load((mapDirectory+"/lighting/"+name).c_str());
            if (t) return t;
        }
        return load("/textures/environment/DefaultPcloud.dds");
    };
    textures={load("/textures/environment/DefaultEnvCube.dds"),
              load("/textures/lights/Default_Light_Ramp.dds"),
              cloud("pcloud_up.dds"),cloud("pcloud_down.dds")};
    return std::all_of(textures.begin(),textures.end(),[](const auto& t) {return bool(t);});
}

void UnitColors::Apply(ShaderPrograms& library) const {
    auto* device=ShaderConstants::Device();
    const auto& s=library.Constants();
    s.SetVector(device,s[ShaderSemantic::GlobalColor],{1,1,1,1});
    s.SetVector(device,s[ShaderSemantic::TeamColor1],primary);
    s.SetVector(device,s[ShaderSemantic::TeamColor2],secondary);
}

bool UnitDraw::Matches(const UserMesh& model) const {
    if (mesh!=model.resource || animateUV.size()!=model.sections.size()) return false;
    for (size_t i=0;i<model.sections.size();++i)
        if (parts[i].blueprint!=model.sections[i].material) return false;
    return true;
}

bool UnitDraw::Prepare(Renderer& renderer,ShaderPrograms& shaders,ID3DDeviceResources& resources,
                       const UnitLighting& lighting,const std::vector<const UserMesh*>& group,
                       unsigned lights) {
    if (group.empty() || !group.front()) return false;
    const auto& model=*group.front();
    if (!model.resource || model.sections.empty()) return false;
    const bool animated=model.Animated();
    auto& scm=*model.resource;
    int weights=animated?scm.Influences():0;
    if (weights<0 || weights>4) return false;
    if (Matches(model) && skinning==weights && lightCount==lights)
        return streams.Prepare(renderer,group,animateUV,animated,lights);

    if (!scm.Upload() || !scm.VerticesBuffer() || !scm.IndicesBuffer()) return false;
    UnitDraw result;
    result.mesh=model.resource;
    result.skinning=weights;
    result.lightCount=lights;
    // A non-default skin changes the color materials only. When the depth
    // pass needs a different set, retain both sets over one geometry stream.
    const auto* first=model.lod && !model.lod->mMaterialSets.empty()
        ? &model.lod->mMaterialSets.front().mMaterials : nullptr;
    const bool alternate=first && !first->empty() && model.sections.front().material!=&first->front();
    std::size_t count=model.sections.size();
    result.animateUV.resize(count);
    result.parts.reserve(count*(alternate?2:1));
    for (std::size_t i=0;i<count*(alternate?2:1);++i) {
        std::size_t j=i%count;
        const auto& section=model.sections[j];
        auto* material=i<count?section.material:&(*first)[std::min(j,first->size()-1)];
        if (!material) return false;
        auto& part=result.parts.emplace_back();
        part.geometry=section.geometry;
        part.blueprint=material;
        part.surface.Prepare(*material,resources,shaders);
        part.surface.lighting=lighting.textures;
        if (part.surface.animateUV) result.animateUV[j]=true;
        if (i>=count) continue;
        // Selecting a cached variant also discovers its constant registers.
        // Resolve the color variant before the first view writes the map and
        // team parameters, including any registers unused by the terrain.
        auto& layout=part.surface.animateUV?scm.FormatWithStream2():scm.Format();
        if (!layout) return false;
        auto index=std::min(lights,2u);
        auto& program=part.surface.passes[index].programs[weights];
        program=part.surface.Compile(shaders,index,weights,lights,layout->Type());
        if (program<0) return false;
    }
    if (!result.streams.Prepare(renderer,group,result.animateUV,animated,lights)) return false;
    *this=std::move(result);
    return true;
}

bool UnitDraw::Ready() const {
    bool ready=true;
    for (auto& part:parts) if (!part.surface.Ready()) ready=false;
    return ready;
}

bool UnitDraw::Draw(Renderer& renderer,ShaderPrograms& shaders,const UnitInputs& inputs,
                    bool blended,unsigned& draws) {
    return DrawSections(renderer,shaders,inputs,blended?1:0,draws);
}

bool UnitDraw::DrawAll(Renderer& renderer,ShaderPrograms& shaders,const UnitInputs& inputs,unsigned& draws) {
    return DrawSections(renderer,shaders,inputs,-1,draws);
}

bool UnitDraw::DrawSections(Renderer& renderer,ShaderPrograms& shaders,const UnitInputs& inputs,
                            int blendFilter,unsigned& draws) {
    if (!mesh || !streams.count) return false;
    renderer.SetIndexBuffer(mesh->IndicesBuffer());
    unsigned type=0;
    const auto count=animateUV.size();
    const auto offset=inputs.depth?parts.size()-count:0;
    for (size_t i=0;i<count;++i) {
        auto& part=parts[offset+i];
        auto& surface=part.surface;
        if (!surface.Ready() || (blendFilter>=0 && surface.blend!=blendFilter) ||
            (inputs.depth && (surface.blend || surface.mode<2))) continue;
        auto& layout=surface.animateUV?mesh->FormatWithStream2():mesh->Format();
        if (!layout) return false;
        if (type!=layout->Type()) {
            if (!renderer.SetLayout(layout)) return false;
            type=layout->Type();
        }
        if (!ApplyUnit(renderer,shaders,surface,lightCount,skinning,type,inputs)) return false;
        auto set=[&](const SkinMatrix* first,unsigned registers) {
            shaders.Constants().SetMatrices(ShaderConstants::Device(),reinterpret_cast<const float*>(first),
                                            registers);
            ++draws;
        };
        auto& s=part.geometry;
        DrawUnitBatches(renderer,set,mesh->VerticesBuffer(),streams.instances,streams.uv[i],
                        streams.palette.data(),streams.count,streams.perBatch,streams.bones,
                        mesh->Header().indices,s.firstIndex,3*s.triangles,s.firstVertex,s.vertices);
    }
    return true;
}
} // namespace Moho::draw