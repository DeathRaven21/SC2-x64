#include "UnitDraw.h"
#include "MeshRenderer.h"
#include "Disk.h"
#include "UnitBatches.h"
#include "MeshSections.h"
#include "MeshMaterialVector.h"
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

bool UnitDraw::Matches(const UserMesh& model,const RMeshMaterialBlueprint* replacement) const {
    if (mesh!=model.resource || sources.size()!=model.sections.size()) return false;
    for (size_t i=0;i<model.sections.size();++i)
        if (sources[i]!=(replacement?replacement:model.sections[i].material)) return false;
    return true;
}

bool UnitDraw::Prepare(Renderer& renderer,ShaderPrograms& shaders,ID3DDeviceResources& resources,
                       const UnitLighting& lighting,const std::vector<const UserMesh*>& group,
                       unsigned lights) {
    return Prepare(renderer,shaders,resources,lighting,group,lights,nullptr);
}

bool UnitDraw::Prepare(Renderer& renderer,ShaderPrograms& shaders,ID3DDeviceResources& resources,
                       const UnitLighting& lighting,const std::vector<const UserMesh*>& group,
                       unsigned lights,const RMeshMaterialBlueprint* replacement) {
    if (group.empty() || !group.front()) return false;
    const auto& model=*group.front();
    if (!model.resource || model.sections.empty()) return false;
    const bool animated=model.Animated();
    auto& scm=*model.resource;
    int weights=animated?scm.Influences():0;
    if (weights<0 || weights>4) return false;
    if (Matches(model,replacement) && skinning==weights && lightCount==lights)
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
    const bool alternate=!replacement && first && !first->empty() && model.sections.front().material!=&first->front();
    std::size_t count=model.sections.size();
    result.animateUV.resize(count);
    result.sources.reserve(count);
    result.materials.resize(alternate?2:1);
    for (auto& set:result.materials) {
        bool color=&set==&result.materials.back();
        for (std::size_t i=0;i<count;++i) {
            const auto& section=model.sections[i];
            auto* source=replacement ? replacement :
                color ? section.material : &(*first)[std::min(i,first->size()-1)];
            if (!source) return false;
            if (color) result.sources.push_back(source);
            // Older models populate only their first material set.
            if (color && alternate && scm.Header().version<=5) continue;
            auto material=std::make_shared<MeshMaterial>();
            material->Prepare(*source,resources,shaders);
            material->lighting=lighting.textures;
            material->firstIndex=section.geometry.firstIndex;
            material->indexCount=3*section.geometry.triangles;
            material->firstVertex=section.geometry.firstVertex;
            material->vertexCount=section.geometry.vertices;
            if (model.lod && scm.Header().version>5) material->setOrdinal=model.lod->mOrdinal;
            InsertMeshMaterial(set,i,std::move(material));
        }
        SortMeshMaterials(set,int(set.size()));
        for (std::size_t i=0;i<set.size();++i) {
            auto& material=*set[i];
            if (material.animateUV) result.animateUV[i]=true;
            if (!color) continue;
            // Resolve the color variant before the first view writes map and
            // team constants, including registers unused by the terrain.
            auto& layout=material.animateUV?scm.FormatWithStream2():scm.Format();
            if (!layout) return false;
            auto index=std::min(lights,2u);
            auto& program=material.passes[index].programs[weights];
            program=material.Compile(shaders,index,weights,lights,layout->Type());
            if (program<0) return false;
        }
    }
    if (!result.streams.Prepare(renderer,group,result.animateUV,animated,lights)) return false;
    *this=std::move(result);
    return true;
}

void UnitDraw::PendingTextures(std::vector<std::shared_ptr<ID3DTextureSheet>>& textures) const {
    for (const auto& set:materials)
        for (const auto& material:set)
            for (const auto& texture:material->textures)
                if (texture && !texture->IsReady()) textures.push_back(texture);
}

bool UnitDraw::Ready() const {
    bool ready=true;
    for (auto& set:materials)
        for (auto& material:set) if (!material->Ready()) ready=false;
    return ready;
}

bool UnitDraw::Draw(Renderer& renderer,ShaderPrograms& shaders,const UnitInputs& inputs,
                    bool blended,unsigned& draws) {
    return DrawSections(renderer,shaders,inputs,blended?1:0,draws);
}

bool UnitDraw::DrawAll(Renderer& renderer,ShaderPrograms& shaders,const UnitInputs& inputs,unsigned& draws) {
    return DrawSections(renderer,shaders,inputs,-1,draws);
}

namespace {
struct SectionCommands {
    gpg::gal::Renderer& renderer;
    ShaderPrograms& shaders;
    const UnitInputs& inputs;
    RScmResource& mesh;
    UnitStreams& streams;
    int skinning;
    unsigned lights;
    unsigned& draws;

    bool Begin(const MeshMaterialSet&) {
        renderer.SetIndexBuffer(mesh.IndicesBuffer());
        return streams.count!=0;
    }
    const auto& Layout(bool animatedUV) const {
        return animatedUV ? mesh.FormatWithStream2() : mesh.Format();
    }
    bool SetLayout(const std::shared_ptr<gpg::gal::VertexFormat>& layout) {
        return renderer.SetLayout(layout);
    }
    bool Apply(MeshMaterial& material,unsigned type) {
        return ApplyUnit(renderer,shaders,material,inputs.depth?0:lights,skinning,type,inputs);
    }
    void Draw(const MeshMaterial& material,unsigned slot) {
        auto set=[&](const SkinMatrix* first,unsigned registers) {
            shaders.Constants().SetMatrices(ShaderConstants::Device(),reinterpret_cast<const float*>(first),
                                            registers);
            ++draws;
        };
        // A single animated section has no second slot to address.
        if (slot>=streams.uv.size()) slot=0;
        DrawUnitBatches(renderer,set,mesh.VerticesBuffer(),streams.instances,streams.uv[slot],
                        streams.palette.data(),streams.count,streams.perBatch,streams.bones,
                        mesh.Header().indices,material.firstIndex,material.indexCount,
                        material.firstVertex,material.vertexCount);
    }
};
} // namespace

bool UnitDraw::DrawSections(Renderer& renderer,ShaderPrograms& shaders,const UnitInputs& inputs,
                            int blendFilter,unsigned& draws) {
    if (!mesh || !streams.count || streams.uv.empty()) return false;
    SectionCommands commands{renderer,shaders,inputs,*mesh,streams,skinning,lightCount,draws};
    return DrawMeshSections(materials,1,inputs.depth,blendFilter,commands);     // 0x9ed2b0, 0x9ed590
}
} // namespace Moho::draw
