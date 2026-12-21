#include "VisionPass.h"
#include "VisionGeometry.h"
#include "ShaderPrograms.h"
#include "UserFrame.h"
#include "gpg/Bdf.h"
#include <cstring>

namespace Moho::draw {
namespace {
using namespace gpg::gal;
using S=ShaderSemantic;

class Scene {
    Renderer& renderer;
    OutputContext output;
    Viewport viewport{};
public:
    explicit Scene(Renderer& r) : renderer(r) {
        renderer.GetOutput(output);
        renderer.GetViewport(viewport);
        renderer.BeginScene();
    }
    ~Scene() {
        renderer.UnsetVertexBuffer(1);
        renderer.UnsetVertexBuffer(0);
        renderer.UnsetIndexBuffer();
        renderer.GetPipelineState()->ClearTextures();
        renderer.EndScene();
        renderer.SetOutput(output);
        renderer.SetViewport(viewport);
    }
};

bool Surface(Renderer& r,std::shared_ptr<RenderTarget>& t,unsigned w,unsigned h,unsigned format) {
    if (!w || !h) return false;
    if (t && t->GetContext().width==w && t->GetContext().height==h &&
        t->GetContext().format==format) return true;
    auto next=r.CreateRenderTarget({w,h,format});
    if (!next) return false;
    t=std::move(next);
    return true;
}

void Bind(ShaderPrograms& library,const ShaderBinding& binding,RenderTarget& texture) {
    for (auto stage:*binding.stages) {
        texture.Bind(stage);
        library.SetSampler(stage,binding.sampler);
    }
}
} // namespace

struct VisionPass::Resources {
    VisionGeometry geometry;
    std::shared_ptr<Target> mask,composite;
    std::shared_ptr<VertexFormat> layout;
    std::shared_ptr<VertexBuffer> screen;
    int program=-1;
    ShaderBinding source,fogSource;

    bool Initialize(Renderer& renderer,ShaderPrograms& library) {
        if (!geometry.Initialize(renderer,library)) return false;
        layout=renderer.GetVertexFormat(3);
        screen=renderer.CreateVertexBuffer({1,4,32,1});
        if (!layout || !screen) return false;
        static constexpr float quad[4][8]={
            {-1, 1,0,1,0,0,0,0}, {-1,-1,0,1,0,1,0,1},
            { 1, 1,0,1,1,0,1,0}, { 1,-1,0,1,1,1,1,1}
        };
        void* data=screen->Lock(0,0,0);
        if (!data) return false;
        std::memcpy(data,quad,sizeof(quad));
        screen->Unlock();
        // ColorCorrect without a color grading lookup, 0x9fb23c..0x9fb44b.
        program=library.GetProgram("/effects/frame.hlsl","ColorCorrect",{{"FOG","1"}},
                                   "ScreenState",3,true,true);
        if (program==-1) return false;
        source=library.GetBinding(program,"SourceMap","ScreenSampler");
        fogSource=library.GetBinding(program,"FogOfWarSourceMap","ScreenSampler");
        return source.stages && fogSource.stages;
    }
};

VisionPass::VisionPass()=default;
VisionPass::~VisionPass()=default;
std::shared_ptr<gpg::gal::RenderTarget> VisionPass::Mask() const {
    return enabled ? resources->mask : nullptr;
}
void VisionPass::Reset() {
    resources.reset();
    enabled=false;
}

bool VisionPass::ReadInfo(const gpg::Bdf& map) {
    if (!map.Count() || map.Size(0)<0x1c0) return false;
    auto read=[&](unsigned offset) {
        float value;
        std::memcpy(&value,map.Data(0)+offset,sizeof(value));
        return value;
    };
    std::uint32_t version;
    std::memcpy(&version,map.Data(0),4);
    if (version!=17) return false;
    // Upper limit, lower limit and fade width. The world converts these
    // intervals to a symmetric test in the depth shader at 0xa020ce.
    auto band=[&](unsigned offset) {
        const float high=read(offset),low=read(offset+4),fade=read(offset+8);
        const float middle=low+(high-low)*.5f;
        return gpg::Vector3{middle,high-middle-fade,1.f/fade};
    };
    fogHeight=band(0x1a8);
    intelHeight=band(0x1b4);
    return true;
}

bool VisionPass::Project(Renderer& renderer,ShaderPrograms& library,
                         const UserFrameReceiver& receiver,const Camera&,
                         float fraction,TerrainFrame& frame,TerrainTargets& inputs) {
    enabled=false;
    inputs.fogIntel=nullptr;
    // The observer sentinel is independent of the focused army (0xa02a83).
    if (receiver.localArmy==~0u || !receiver.fogOfWar || !fogOverride.value_or(true)) return true;
    if (!receiver.vision) return false;
    if (!resources) {
        auto next=std::make_unique<Resources>();
        if (!next->Initialize(renderer,library)) return false;
        resources=std::move(next);
    }
    auto& r=*resources;
    // The original two world targets use half-map resolution (0xa002b0).
    // Render the entire map, including units outside this camera frustum.
    const auto half=receiver.vision->Root().from.center;
    if (!Surface(renderer,r.mask,unsigned(half.x),unsigned(half.y),2)) return false;
    auto* d=ShaderConstants::Device();
    const auto& c=library.Constants();
    c.SetVector3(d,c[S::FogOfWarHeightValues],fogHeight);
    c.SetVector3(d,c[S::IntelHeightValues],intelHeight);
    c.SetVector(d,c[S::FogIntel],{.5f/half.x,.5f/half.y,frame.fogWidth,frame.intelWeight});
    Scene scene(renderer);
    r.geometry.Draw(renderer,library,*receiver.vision,fraction,shrink,frame.fogWidth,r.mask);
    inputs.fogIntel=r.mask.get();
    enabled=true;
    return true;
}

bool VisionPass::Composite(Renderer& renderer,ShaderPrograms& library,const TerrainView& view) {
    if (!enabled) return true;
    if (!resources || !view.Color() || !view.DepthMap() || view.DepthMap()->GetContext().format!=7)
        return false;
    auto& r=*resources;
    const auto& color=view.Color()->GetContext();
    if (!Surface(renderer,r.composite,color.width,color.height,color.format)) return false;
    {
        Scene scene(renderer);
        renderer.SetOutput({r.composite,nullptr,~0u,~0u});
        renderer.SetViewport({0,0,color.width,color.height,0,1});
        renderer.SetLayout(r.layout);
        renderer.SetVertexBuffer(0,r.screen,1,0);
        const auto& c=library.Constants();
        c.SetVector2(ShaderConstants::Device(),c[S::ScreenTexOffset],.5f/color.width,.5f/color.height);
        library.SetProgram(r.program);
        Bind(library,r.source,*view.Color());
        Bind(library,r.fogSource,*view.DepthMap());
        renderer.Draw({5,4,0});
    }
    renderer.Stretch(r.composite,view.Color(),nullptr,nullptr,false);
    return true;
}
} // namespace Moho::draw
