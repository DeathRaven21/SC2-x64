// Check the final textured triangles delivered by the player scene painter.
// No window, graphics adapter, game assets or shader compilation are needed.
#include "research_panel_native.h"
#include "../src/moho/ResearchControls.h"
#include "../src/moho/UISceneDraw.h"
#include "../src/moho/UISceneDefaults.h"
#include "../src/moho/PrimBatcher.h"
#include "../src/moho/BatchAtlas.h"
#include "cd3d_probe.h"
#undef Check
#include <cmath>
#include <stdexcept>

namespace {
using namespace Moho;
using namespace Moho::ui;
namespace gal=gpg::gal;
using U=std::uint32_t;
void Check(bool value,const char* why) {
    if (!value) throw std::runtime_error(why);
}

std::vector<TextureVertex> vertices;
std::vector<std::uint16_t> indices;
unsigned submitted=0;
struct Stream final : ID3DVertexStream {
    std::shared_ptr<gal::VertexBuffer> GetBuffer() const override { return {}; }
    void* Lock(U,U count,bool,bool) override { vertices.resize(count);return vertices.data(); }
    void Unlock() override {}
};
struct Vertices final : ID3DVertexSheet {
    mutable Stream stream;
    ID3DVertexStream* GetStream(U) const override { return &stream; }
    U GetCount() const override { return 8192; }
    void Bind() override {}
    void Unbind() override {}
};
struct Indices final : ID3DIndexSheet {
    void* Lock(U,U count,bool,bool) override { indices.resize(count);return indices.data(); }
    U GetCount() const override { return 12288; }
    void Bind() override {}
    void Unbind() override {}
};
struct Texture final : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {64,8,0}; }
    std::shared_ptr<gal::Texture> GetTexture() const override { return {}; }
};
struct Resources final : D3DDeviceServices {
    std::shared_ptr<Texture> sheet=std::make_shared<Texture>();
    void RestoreResources(bool) override {}
    void LoseResources() override {}
    void ShutdownResources() override {}
    void ResetCache() override {}
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { return {}; }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override { return sheet; }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U,U,U,bool) override { return sheet; }
    ID3DVertexSheet* CreateVertexSheet(U,U,ID3DVertexFormat*) override { return new Vertices; }
    ID3DIndexSheet* CreateIndexSheet(U,U) override { return new Indices; }
};
struct Shaders final : ShaderBindings {
    int GetProgram(const std::string&,const std::string&,const ShaderDefines&,
                   const std::string&,unsigned,bool,bool) override { return 0; }
};
struct Renderer final : device_test::RendererProbe {
    void DrawIndexed(const gal::DrawIndexedContext& call) override {
        Check(call.vertexCount==vertices.size() && call.indexCount==indices.size(),"upload counts");
        ++submitted;
    }
};

void Exercise() {
    researchpanel::Native fixture{researchpanel::Plan(1)};
    fixture.Run("research_grid.grid_line_height=8 research_grid.grid_line_texture_active='lit' "
                "research_grid.grid_line_texture_inactive='dim'");
    auto& panel=fixture.panel;
    panel.Load();
    Scene scene;
    scene.width=320;
    scene.height=240;
    auto frame=NewImage("grid_frame");
    scene.AddLayer(frame);
    LayerList controls;
    std::vector<Element> cells,links;
    ResearchControls grid(scene,cells,links,controls);
    auto nodes=panel.Nodes("UEF_LAND");
    for (unsigned i=0;i<3;++i) {
        nodes[i].column=int(i)+1;
        nodes[i].row=i==2?2:1;
        nodes[i].flags=i==2?0:2;
        nodes[i].prerequisites.clear();
        if (i) nodes[i].prerequisites.push_back(nodes[i-1].tech);
    }
    bool dirty=true;
    grid.Build(panel,nodes,true,dirty);
    Check(links.size()==2 && links[0].style.textures[0]=="lit" &&
          links[1].style.textures[0]=="dim","research links");
    for (auto* cell:controls) cell->visible=false;
    CD3DDevice device;
    device.SetResources(std::make_unique<Resources>());
    BatchAtlas atlas(device);
    Shaders shaders;
    PrimBatcher batch(device,atlas,shaders);
    ScenePainter painter(*device.GetResources());
    for (auto& line:links) {
        Check(line.rect.y0>line.rect.y1 && painter.Prepare(line),"inverted strip");
    }
    Check(painter.Draw(batch,scene,{320,240,nullptr,nullptr,{}}),"paint");
    Check(painter.Images()==2 && submitted==1 && vertices.size()==8 &&
          indices==std::vector<std::uint16_t>{0,1,2,2,3,0,4,5,6,6,7,4},"missing link triangles");
    bool horizontal=false,diagonal=false;
    for (unsigned i:{0u,4u}) {
        auto& a=vertices[i];auto& b=vertices[i+1];auto& c=vertices[i+2];auto& d=vertices[i+3];
        Check(a.texCoord.u==0 && a.texCoord.v==0 && b.texCoord.u==1 && b.texCoord.v==0 &&
              c.texCoord.u==1 && c.texCoord.v==1 && d.texCoord.u==0 && d.texCoord.v==1,"link UVs");
        auto left=(b.position+c.position)*.5f;
        auto right=(a.position+d.position)*.5f;
        auto width=b.position-a.position;
        auto height=a.position-d.position;
        Check(width.x*height.y-width.y*height.x>0,"signed strip orientation");
        Check(std::abs(std::hypot(height.x,height.y)-8)<.001f,"strip height");
        // The button center uses its width for both axes (0xbfb400).
        auto matches=[](gpg::Vector3 p,int x,int y){return std::hypot(p.x-x,p.y-y)<1.f;};
        horizontal|=matches(left,28,28) && matches(right,84,28);
        diagonal|=matches(left,84,28) && matches(right,140,74);
    }
    Check(horizontal && diagonal,"connector endpoints");
    grid.Clear();
}
} // namespace

int main() {
    gpg::gal::Device::Create<Renderer,Renderer>(gpg::gal::DeviceContext(gpg::gal::DeviceContext::D3D9));
    try {
        Exercise();
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Research draw failed: %s\n",e.what());
        gpg::gal::Device::Destroy();
        return 1;
    }
    gpg::gal::Device::Destroy();
    std::puts("Research links submitted both lit and dim textured strips");
    return 0;
}
