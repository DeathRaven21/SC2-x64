#pragma once
#include "Camera.h"
#include "D3DResources.h"
#include "ResourceManager.h"
#include "ShaderBindings.h"
#include "gpg/PipelineState.h"
#include "gpg/Renderer.h"
#include "gpg/Texture.h"

namespace gpg { class Bdf; }
namespace Moho {
class STIMap;

namespace draw {
// The sky is a cube with its center on the water plane. Its shader pins
// clip-space Z to W so it only fills gaps left by opaque terrain.
class SkyDome final : public ResourceWatcher {
    std::string path="/textures/environment/DefaultEnvCube.dds";
    gpg::AxisAlignedBox bounds{};
    float elevation=0;
    int program=-1;
    ShaderBinding binding;
    std::shared_ptr<gpg::gal::Texture> sky;
    std::shared_ptr<gpg::gal::VertexFormat> format;
    std::shared_ptr<gpg::gal::VertexBuffer> vertices;
    std::shared_ptr<gpg::gal::IndexBuffer> indices;
    bool Prepare(gpg::gal::Device&,ShaderBindings&,ID3DDeviceResources&);      // 0xa12400
    bool CreateVertices(gpg::gal::Device&);                                    // 0xa12850
    bool CreateIndices(gpg::gal::Device&);                                     // 0xa12a90
public:
    bool ReadInfo(const gpg::Bdf&);
    const std::string& TexturePath() const { return path; }
    const gpg::AxisAlignedBox& Bounds() const { return bounds; }
    float Elevation() const { return elevation; }
    void SetTexture(const std::string&);                                       // 0xa121b0
    void SetBounds(const STIMap&);
    void SetBounds(const gpg::AxisAlignedBox&,float height);                    // 0xa12170
    void OnChanged(const char*) override { sky.reset(); }                       // 0xa123f0
    void Release();                                                            // 0xa123b0

    // Called between the solid terrain and unit passes in each view.
    template<class Render>
    bool Draw(Render& renderer,ShaderBindings& library,ID3DDeviceResources& resources,
              const Camera& camera) {                                         // 0xa121d0
        if (!Prepare(renderer,library,resources)) return false;
        library.SetViewProjection(camera.matrices.viewProjection);
        renderer.SetLayout(format);
        renderer.SetVertexBuffer(0,vertices,1,0);
        renderer.SetIndexBuffer(indices);
        library.SetProgram(program);
        if (binding.stages) for (unsigned stage:*binding.stages) {
            if (sky) sky->Bind(stage);
            else renderer.GetPipelineState()->ClearTexture(stage);
            library.SetSampler(stage,binding.sampler);
        }
        renderer.DrawIndexed({4,0,8,36,0,0});
        return true;
    }
};
} // namespace draw
} // namespace Moho
