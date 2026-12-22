#include "ScenePostProcess.h"
#include "D3DDevice.h"
#include "RenderViewport.h"
#include "SceneRender.h"
#include "MapSection.h"
#include "ResourceManager.h"
#include "ShaderPrograms.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/PipelineState.h"
#include "gpg/Texture.h"
#include <cstring>

namespace Moho::draw {
namespace gal=gpg::gal;

ScenePostProcess::ScenePostProcess()=default;
ScenePostProcess::~ScenePostProcess()=default;
void ScenePostProcess::Reset() { resources.reset(); }

bool ScenePostProcess::ReadInfo(const gpg::Bdf& file) {
    if (!file.Count() || file.Size(0)<0x1fc) return false;
    MapSection section{file,file.Data(0),file.Size(0)};
    auto word=[&](unsigned offset) { return section.Read(section.base+offset); };
    auto value=[&](unsigned offset) {
        float result;
        std::memcpy(&result,section.base+offset,4);
        return result;
    };
    if (word(0)!=17) return false;
    // World fields +0x70 and +0x8c contain the sight and fog LUT paths
    // (0xa851a4). The middle lookup is empty in the world renderer.
    auto path=[&](unsigned offset) {
        return word(offset)==~0u?"":section.String(section.base+offset);
    };
    auto* sight=path(0xfc);
    auto* fog=path(0x100);
    if (!sight || !fog) return false;
    post::Settings s;
    s.enabled=word(0x164)!=0;
    s.gain=value(0x168);
    s.sigma=value(0x16c);
    s.strength=value(0x170);
    s.iterations=int(word(0x174));
    s.spacing=value(0x178);
    s.spacingScale=value(0x17c);
    s.star={word(0x180)!=0,value(0x184),word(0x188),value(0x18c),value(0x190),
            value(0x194),value(0x198),value(0x19c),word(0x1a0)};
    s.focus={value(0x1c4),value(0x1c8),value(0x1cc),value(0x1d0),value(0x1d4),
             value(0x1d8),value(0x1dc),word(0x1c0)!=0};
    if (s.star.enabled && (s.star.passes>3 || !s.star.passes || !s.star.rays || !s.star.spacing))
        return false;
    paths={sight,"",fog};
    settings=s;
    return true;
}

struct ScenePostProcess::Resources final : ResourceWatcher {
    gal::Renderer& renderer;
    ShaderPrograms& library;
    ID3DDeviceResources& device;
    post::Programs programs;
    const post::Palette palette=post::StarPalette();
    std::array<std::shared_ptr<gal::Texture>,3> grading{};
    std::array<std::shared_ptr<gal::RenderTarget>,6> targets{};
    std::shared_ptr<gal::VertexFormat> layout;
    std::shared_ptr<gal::VertexBuffer> screen;
    bool changed=true;
    unsigned width=0,height=0;

    Resources(gal::Renderer& r,ShaderPrograms& lib,ID3DDeviceResources& d)
        : renderer(r),library(lib),device(d) {}

    bool Initialize() {
        layout=renderer.GetVertexFormat(3);
        screen=renderer.CreateVertexBuffer({1,4,32,1});
        if (!layout || !screen) return false;
        static constexpr float vertices[4][8]={                                // 0x9fd9e0
            {-1,-1,1,1,0,1,0,0}, {1,-1,1,1,1,1,1,0},
            {-1, 1,1,1,0,0,0,1}, {1, 1,1,1,1,0,1,1}
        };
        auto* data=screen->Lock(0,0,0);
        if (!data) return false;
        std::memcpy(data,vertices,sizeof vertices);
        screen->Unlock();
        return programs.Initialize(library);
    }
    void OnChanged(const char*) override { changed=true; }
    bool Lookup(unsigned index,const std::string& name) {
        auto sheet=device.LoadTexture(name.c_str(),this,true);
        if (!sheet) return false;
        grading[index]=sheet->GetTexture();
        return true;
    }
    bool Configure(const post::Looks& names) {
        if (!changed && programs.Matches(names)) return true;
        ResourceWatcher::Reset();
        grading={};
        programs.filters[unsigned(post::Program::Correct)].token=-1;
        if (!programs.Configure(library,names,*this)) return false;
        changed=false;
        return true;
    }
    auto& Image(post::Surface surface) {
        return targets[unsigned(surface)-unsigned(post::Surface::Half)];
    }
    bool Create(post::Surface surface,unsigned w,unsigned h,unsigned format) {
        auto& texture=Image(surface);
        texture=renderer.CreateRenderTarget({w,h,format});
        return bool(texture);
    }
    void Quad() {
        renderer.SetLayout(layout);
        renderer.SetVertexBuffer(0,screen,1,0);
        renderer.Draw({5,4,0});
    }
    void Output(const std::shared_ptr<gal::RenderTarget>& target) {
        renderer.SetOutput({target,nullptr,~0u,~0u});
    }
    bool Resize(unsigned w,unsigned h) {
        if (w<4 || h<4) return false;
        if (width==w && height==h) return true;
        width=height=0;
        if (!post::Allocate(*this,w,h)) return false;
        width=w; height=h;
        return true;
    }
};

template<class Owner>
struct ScenePostProcess::Submission {
    Owner& resources;
    const std::shared_ptr<gal::RenderTarget>& source;
    const std::shared_ptr<gal::RenderTarget>& depth;
    const std::shared_ptr<gal::RenderTarget>& output;
    const post::Filter* filter=nullptr;
    using S=ShaderSemantic;

    void ClearTextures() { resources.renderer.GetPipelineState()->ClearTextures(); }
    void Clear() { resources.renderer.Clear(true,false,false,0,1,0); }
    void Viewport(unsigned w,unsigned h) { resources.renderer.SetViewport({0,0,w,h,0,1}); }
    void Target(post::Surface t) {
        if (t==post::Surface::Output) resources.Output(output);
        else resources.renderer.SetOutput({resources.Image(t),nullptr,~0u,~0u});
    }
    void Pair(S s,float x,float y) {
        auto& c=resources.library.Constants();
        c.SetVector2(ShaderConstants::Device(),c[s],x,y);
    }
    void DepthOfField(float x,float y) { Pair(S::DepthOfFieldValues,x,y); }
    void Sharpen(const gpg::Vector4& v) {
        auto& c=resources.library.Constants();
        c.SetVector(ShaderConstants::Device(),c[S::SharpenValues],v);
    }
    void Offset(float x,float y) { Pair(S::ScreenTexOffset,x,y); }
    void BloomValues(float x,float y) { Pair(S::BloomValues,x,y); }
    void Taps(const gpg::Vector4* samples,unsigned count) {
        auto& c=resources.library.Constants();
        c.SetVectorArray(ShaderConstants::Device(),c[S::GaussianSamples],samples,count);
    }
    void Select(post::Program id) {
        filter=&resources.programs.filters[unsigned(id)];
        resources.library.SetProgram(filter->token);
    }
    void Texture(post::Surface texture,unsigned slot,bool sampler=true) {
        using T=post::Surface;
        auto& input=filter->inputs[slot];
        if (!input.stages) return;
        for (auto stage:*input.stages) {
            if (texture==T::Color) source->Bind(stage);
            else if (texture==T::Depth) depth->Bind(stage);
            else if (texture>=T::Grade1 && texture<=T::Fog) {
                auto& volume=resources.grading[unsigned(texture)-unsigned(T::Grade1)];
                if (volume) volume->Bind(stage);
                else resources.renderer.GetPipelineState()->ClearTexture(stage);
            } else resources.Image(texture)->Bind(stage);
            if (sampler) resources.library.SetSampler(stage,input.sampler);
        }
    }
    void Quad() { resources.Quad(); }
};

bool ScenePostProcess::Composite(gal::Renderer& renderer,ShaderPrograms& library,
                                 ID3DDeviceResources& device,const TerrainView& view,
                                 const Camera& camera,float distance,bool fog) {
    if (!view.color || !view.refraction || !view.linearDepth ||
        (fog && view.linearDepth->GetContext().format!=7)) return false;
    if (!resources || &resources->renderer!=&renderer || &resources->library!=&library ||
        &resources->device!=&device) {
        auto next=std::make_unique<Resources>(renderer,library,device);
        if (!next->Initialize()) return false;
        resources=std::move(next);
    }
    if (!resources->Resize(view.width,view.height) || !resources->Configure(paths)) return false;
    Submission<Resources> host{*resources,view.refraction,view.linearDepth,view.color};
    post::Pass pass{view.width,view.height,fog,depthOfField,colorCorrect,bloom,stars};
    gal::OutputContext previous;
    gal::Viewport viewport{};
    renderer.GetOutput(previous);
    renderer.GetViewport(viewport);
    renderer.Stretch(view.color,view.refraction,nullptr,nullptr,false);
    renderer.BeginScene();
    host.Target(post::Surface::Output);
    host.Viewport(view.width,view.height);
    float farPlane=-ProjectPoint(camera.inverseProjection,{0,0,1}).z;
    settings.focus.Apply(host,distance,farPlane);
    pass.Draw(host,settings,resources->palette);
    renderer.UnsetVertexBuffer(0);
    host.ClearTextures();
    renderer.EndScene();
    renderer.SetOutput(previous);
    renderer.SetViewport(viewport);
    return true;
}

// The display head already captured color and published its focus constants.
// Share the bloom surfaces with reflections and return to this same head.
bool ScenePostProcess::CompositeHead(WRenViewport& viewport,ShaderPrograms& library,
                                     unsigned index,bool fog,bool depth) const {
    auto& device=viewport.host.Device();
    auto& bloom=viewport.bloom[index];
    auto& color=viewport.targets.refraction[index];
    auto& linear=viewport.targets.linearDepth[index];
    if (!color || !linear || !bloom.quad.sheet) return false;
    auto source=color->GetTarget();
    auto target=device.HeadColor(index);
    if (!source || !target) return false;
    auto output=target->GetTarget();
    if (!output) return false;
    struct Head {
        gal::Renderer& renderer;
        ShaderPrograms& library;
        CD3DDevice& device;
        BloomRenderer& bloom;
        post::Programs& programs;
        std::array<std::shared_ptr<gal::Texture>,3> grading{};
        bool Lookup(unsigned i,const std::string& name) {
            auto& sheet=bloom.textures[i];
            sheet=device.GetResources()->LoadTexture(name.c_str(),&bloom,true);
            return bool(sheet);
        }
        auto& Image(post::Surface surface) {
            return bloom.targets[unsigned(surface)-unsigned(post::Surface::Half)];
        }
        void Output(const std::shared_ptr<gal::RenderTarget>&) {
            renderer.SetOutput(renderer.GetHeadOutput(bloom.head));
        }
        void Quad() { bloom.quad.Draw(device); }
    } resources{viewport.host.Renderer(),library,device,bloom,bloom.programs};
    auto& programs=bloom.programs;
    if (!programs.Matches(paths)) {
        bloom.ResourceWatcher::Reset();
        bloom.textures={};
        if (!programs.Configure(library,paths,resources)) return false;
    }
    for (unsigned i=0;i<bloom.textures.size();++i)
        if (auto& texture=bloom.textures[i]) resources.grading[i]=texture->GetTexture();
    auto size=viewport.host.HeadSize(index);
    using S=SceneRenderSettings;
    post::Pass pass{unsigned(size.width),unsigned(size.height),fog,
                    S::depthOfField,S::colorCorrect,S::bloom,S::bloomStar};
    auto current=settings;
    current.focus.enabled=depth;
    Submission<Head> host{resources,source,linear,output};
    pass.Draw(host,current,bloom.palette);
    return true;
}
} // namespace Moho::draw
