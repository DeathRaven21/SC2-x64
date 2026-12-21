#include "terrain_frame_native.h"
#include "../src/moho/SkyDome.h"

namespace terrainframe {
struct SkyPass final : draw::SceneGeometry {
    draw::SkyDome& sky;
    gal::DeviceD3D9& renderer;
    Library& library;
    ID3DDeviceResources& textures;
    bool enabled=false;
    SkyPass(draw::SkyDome& s,gal::DeviceD3D9& r,Library& l,ID3DDeviceResources& t)
        :sky(s),renderer(r),library(l),textures(t) {}
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Depth(const draw::Camera&,gal::RenderTarget*,bool,unsigned) override {}
    void Opaque(const draw::Camera& c,const draw::TerrainTargets&) override {
        if (enabled) Require(sky.Draw(renderer,library,textures,c),"Draw sky");
    }
    void Blended(const draw::Camera&,const draw::TerrainTargets&) override {}
};

void Render(gal::DeviceD3D9& renderer,const char* output,int count,char** names) {
    draw::SkyDome sky;
    World world("SC2_MP_001",[&](const gpg::Bdf& file) {
        Require(sky.ReadInfo(file),"Read sky");
    });
    Textures pool(world,true);
    Library library;
    TerrainRenderData gpu;
    Require(gpu.Upload(*world.terrain,renderer,pool.resources,library),"Terrain geometry");
    draw::TerrainView target;
    Require(target.Resize(renderer,width,height),"Create scene output");
    SkyPass pass(sky,renderer,library,pool.resources);
    sky.SetBounds(*world.map);
    draw::Camera camera;
    camera.SetViewport({0,0},{float(width),float(height)});
    camera.SetFPS(float(width)/height);
    float y=world.map->Bounds().high.y+8;
    camera.SetLookAt({530,y,550},{530,y-15,450},{0,1,0});
    draw::TerrainFrame frame;
    frame.time=3;
    frame.focusDistance=100;
    auto capture=[&](bool enable,const char* path=nullptr) {
        pass.enabled=enable;
        Require(target.Draw(renderer,library,pool.resources,gpu,*world.terrain,*world.environment,
                            camera,frame,backdrop,{},&pass),"Sky view");
        return Readback(renderer,target.Color(),path);
    };
    auto baseline=capture(false);
    auto actual=capture(true,output);
    auto repeat=capture(true);
    sky.OnChanged(nullptr);
    auto reloaded=capture(true);
    unsigned background=0,filled=0,unchanged=0;
    for (unsigned i=0;i<actual.size();++i) {
        if (baseline[i]==(backdrop&0xffffff)) {
            ++background;
            filled+=actual[i]!=baseline[i];
        } else unchanged+=actual[i]==baseline[i];
    }
    std::printf("Sky horizon %u filled %u preserved %u repeat %d reload %d\n",
                background,filled,unchanged,repeat==actual,reloaded==actual);
    Require(background>width*height/8 && filled>background*99/100 && unchanged>(actual.size()-background)*9/10 &&
            repeat==actual && reloaded==actual,"Sky horizon and occlusion");
    library.Verify();

    std::set<std::string> cubes;
    BasicBDFLoadInterface io;
    for (int i=0;i<count;++i) {
        gpg::Bdf file(io);
        const std::string map=names[i];
        auto key=Resolve("/maps/"+map+"/"+map+".info.bdf");
        Require(DISK_LoadBdf(file,key.c_str())==gpg::Bdf::Ok && sky.ReadInfo(file),"Read "+key);
        auto path=Resolve(sky.TexturePath());
        if (!cubes.insert(path).second) continue;
        auto texture=pool.resources.LoadTexture(sky.TexturePath().c_str(),nullptr,false);
        auto native=texture?std::dynamic_pointer_cast<gal::TextureD3D9>(texture->GetTexture()):nullptr;
        Require(native && native->Native() && native->Native()->GetType()==D3DRTYPE_CUBETEXTURE,
                "Sky cube texture "+path);
    }
    std::printf("Sky checked %d maps %zu distinct cube textures\n",count,cubes.size());
}
} // namespace terrainframe

int main(int argc,char** argv) {
    using namespace terrainframe;
    if (argc<5) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Archive files(argv[1],argv[2]);
        Display display;
        Render(display.Open(),argv[3],argc-4,argv+4);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Sky pass failed at %s\n",e.what());
        return 1;
    }
    return 0;
}
