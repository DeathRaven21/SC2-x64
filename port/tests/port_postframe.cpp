#include "stock_frame_view.h"
#include "stock_build_input.h"
#include "../src/moho/ScenePostProcess.h"
#include "../src/moho/SceneWater.h"
#include "../src/moho/SceneShadows.h"
#include "../src/moho/VisionPass.h"

namespace postframe {
using namespace stockframe;
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;
int mapCount=0;
char** maps=nullptr;

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame size");
    unsigned n=0;
    for (std::size_t i=0;i<a.size();++i) n+=a[i]!=b[i];
    return n;
}

void CheckData() {
    BasicBDFLoadInterface io;
    std::set<std::string> volumes;
    unsigned bloom=0,stars=0,depth=0,graded=0;
    draw::ScenePostProcess post;
    for (int i=0;i<mapCount;++i) {
        gpg::Bdf file(io);
        std::string id=maps[i];
        auto path=Resolve("/maps/"+id+"/"+id+".info.bdf");
        Require(DISK_LoadBdf(file,path.c_str())==gpg::Bdf::Ok && post.ReadInfo(file),"Post settings "+id);
        bloom+=post.Settings().enabled;
        stars+=post.Settings().star.enabled;
        depth+=post.NeedsDepth();
        graded+=!post.Looks()[0].empty();
        for (auto& name:post.Looks()) {
            if (name.empty()) continue;
            auto key=Resolve(name);
            if (!volumes.insert(key).second) continue;
            auto sheet=device->LoadTexture(name.c_str(),nullptr,false);
            auto native=sheet?std::dynamic_pointer_cast<gal::TextureD3D9>(sheet->GetTexture()):nullptr;
            Require(native && native->Native() && native->Native()->GetType()==D3DRTYPE_VOLUMETEXTURE,
                    "Color correction volume "+name);
        }
    }
    std::printf("Settings %d bloom %u grades %u textures %zu stars %u depth %u\n",
                mapCount,bloom,graded,volumes.size(),stars,depth);
}

struct Content final : draw::SceneGeometry {
    draw::SkyDome sky;
    draw::UnitScene* units=nullptr;
    Library& library;
    explicit Content(Library& l):library(l) {}
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Depth(const draw::Camera& camera,gal::RenderTarget* fog,bool wet,unsigned mask) override {
        if (units) units->Depth(camera,fog,wet,mask);
    }
    void Opaque(const draw::Camera& c,const draw::TerrainTargets& inputs) override {
        Require(sky.Draw(*renderer,library,*device,c),"Sky");
        if (units) units->Opaque(c,inputs);
    }
    void Blended(const draw::Camera& c,const draw::TerrainTargets& inputs) override {
        if (units) units->Blended(c,inputs);
    }
};

void CheckMap(stockworld::Session& s,const std::string& id,bool live) {
    Library library;
    draw::ScenePostProcess post;
    draw::VisionPass vision;
    Content content(library);
    World world(id,[&](const gpg::Bdf& info) {
        Require(post.ReadInfo(info) && vision.ReadInfo(info) && content.sky.ReadInfo(info),"Map info");
    });
    auto& map=*world.map;
    content.sky.SetBounds(map);
    draw::TerrainView target;
    Require(target.Resize(*renderer,width,height) && target.Color()->GetContext().format==3,
            "Default RGB target");
    Require(target.Resize(*renderer,width,height,true) && target.Color()->GetContext().format==2,
            "Scene alpha for bloom");
    TerrainRenderData gpu;
    Require(gpu.Upload(*world.terrain,*renderer,*device,library),"Terrain GPU data");
    draw::TerrainFrame frame;
    frame.width=width;
    frame.height=height;
    frame.time=s.receiver.tick*.1f;
    CameraImpl controller(map.Width(),map.Height());
    gpg::Vector3 focus{663,live?map.SurfaceHeight(663,342):0,342};
    ConfigureWorldCamera(controller,map,{0,0},{float(width),float(height)},live?&focus:nullptr,76);
    auto& lens=controller.View();
    frame.focusDistance=controller.EyeRange();
    if (!live) {
        lens.SetViewport({0,0},{float(width),float(height)});
        lens.SetFPS(float(width)/height);
        float x=map.Width()*.5f,z=map.Height()*.5f,h=map.Bounds().high.y;
        lens.SetLookAt({x,h+z*.4f,z*1.9f},{x,h-8,z},{0,1,0});
        frame.focusDistance=100;
    }
    auto& assets=ResourceManager::Get();
    auto& env=*world.environment;
    const auto dir="/maps/"+id;
    draw::UnitScene scene(*renderer,library,*device,map);
    draw::SceneWater water(*renderer,library,*device,map);
    draw::SceneShadows shadows(*renderer,library,*device,map);
    if (live) {
        Require(scene.LoadLighting(dir) && scene.Update(s.receiver,assets,lens,1),"Models");
        content.units=&scene;
        Require(shadows.Initialize(dir,2) && shadows.Prepare(s.receiver,assets,controller,1,env),"Shadows");
        Require(water.Initialize(dir,3) && water.Prepare(s.receiver,assets,lens,1,env,*world.terrain),
                "Water");
        auto ready=[&]{return scene.Ready() && shadows.Ready() && water.Ready();};
        for (int i=0;i<3000 && !ready();++i) Sleep(2);
        Require(ready(),"Player textures");
    }
    auto render=[&](bool effect,bool legacy=false,const char* file=nullptr) {
        draw::TerrainTargets inputs;
        if (live) {
            Require(vision.Project(*renderer,library,s.receiver,lens,1,frame,inputs) && vision.Enabled(),
                    "Vision mask");
            Require(shadows.Draw(inputs) &&
                    water.Draw(gpu,*world.terrain,env,lens,frame,content.sky,inputs,&shadows.Layout()),
                    "Shadow and water");
        }
        Require(target.Draw(*renderer,library,*device,gpu,*world.terrain,env,lens,frame,backdrop,inputs,
                            &content,nullptr,post.NeedsDepth()),"Scene");
        if (effect)
            Require(post.Composite(*renderer,library,*device,target,lens,frame.focusDistance,vision.Enabled()),
                    "Postprocess");
        if (legacy) Require(vision.Composite(*renderer,library,target),"Fog");
        return Readback(*renderer,target.Color(),file);
    };
    // SC2_MP_204 changes even without the post pass on its first terrain
    // submission. Require two identical inputs before comparing the effects.
    render(false);
    auto original=render(false);
    Require(render(false)==original,"Stable unprocessed scene");
    auto active=render(true,false,live?output:nullptr);
    Require(render(false)==original,"Postprocess state restored");
    auto repeat=render(true);
    post.stars=false;
    auto noStar=render(true);
    post.stars=true;
    post.bloom=false;
    auto corrected=render(true);
    post.depthOfField=false;
    auto noDepth=render(true);
    post.depthOfField=true;
    post.colorCorrect=false;
    auto off=render(true);
    post.colorCorrect=post.bloom=true;
    auto prior=render(false,live);
    post.Reset();
    auto restored=render(true);
    unsigned changes=Changed(active,corrected);
    unsigned grade=Changed(noDepth,prior);
    unsigned depth=Changed(corrected,noDepth);
    unsigned star=Changed(noStar,active);
    unsigned replay=Changed(repeat,active)+Changed(restored,active);
    std::printf("Post %s bloom %u grade %u star %u focus %u fog %u off %u repeat %u\n",id.c_str(),
                changes,grade,star,depth,Changed(original,prior),Changed(original,off),replay);
    library.Verify();
    Require(changes && !replay && off==original,"Bloom repeat and disabled");
    if (live) {
        Require(original!=prior && corrected==prior && scene.Good(),"Fog composition");
        // The two generators glow, while most of the grass stays unchanged.
        // With RGB-only scene targets the bloom mask would be solid white.
        Require(changes<original.size()/10,"Bloom confined to bright objects");
    }
    if (!post.Looks()[0].empty()) Require(grade,"Color correction");
    if (post.NeedsDepth()) Require(depth,"Depth of field");
    if (post.Settings().star.enabled) Require(star,"Star contribution");
}

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
    stockbuild::WithSession(sim,client,[&](stockworld::Session& s){
        s.receiver.vision=&vision;
        for (int i=0;i<3;++i) client.Advance();
        CheckData();
        CheckMap(s,"SC2_MP_001",true);
        CheckMap(s,"SC2_MP_106",false);
        CheckMap(s,"SC2_MP_306",false);
        CheckMap(s,"SC2_MP_204",false);
    });
}
} // namespace postframe

int main(int argc,char** argv) {
    using namespace postframe;
    if (argc<5) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Display display;
        renderer=&display.Open();
        UserUnit::RegisterReflection();
        CDiskWatchHost watch;
        D3DResourceCalls calls;
        calls.watch=&watch;
        calls.resources=&ResourceManager::Get();
        calls.read=DISK_CopyFile;
        CD3DDeviceResources resources(calls);
        device=&resources;
        output=argv[3];
        mapCount=argc-4;
        maps=argv+4;
        return stockskirmish::Run(false,Observe,argv[1],argv[2],device);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Postprocess frame failed at %s\n",e.what());
        return 1;
    }
}
