#include "terrain_frame_native.h"

namespace terrainframe {
void Render(World& world,gal::DeviceD3D9& renderer,const char* output) {
    Textures pool(world,true);
    Library library;
    TerrainRenderData gpu;
    Require(gpu.Upload(*world.terrain,renderer,pool.resources,library),"Terrain geometry upload");
    for (size_t i=0;i<gpu.surfaces.size();++i) {
        const auto& m=world.terrain->Chunks()[i].material;
        auto& s=gpu.surfaces[i];
        Require(s.base.program>=0 && s.visibility.program>=0 &&
                (m.water || (s.depth.program>=0 && s.z.program>=0)),"Compile "+m.name);
    }
    library.Verify();
    draw::TerrainView target;
    Require(target.Resize(renderer,width,height) &&
            static_cast<gal::DepthStencilTargetD3D9&>(*target.DepthStencil()).Surface(),
            "Terrain frame targets");

    auto drawFrame=[&](const char* path,float time,float shift) {
        const float x=world.map->Width()*.5f+shift,z=world.map->Height()*.5f;
        gpg::Vector3 center{x,world.map->SurfaceHeight(x,z),z};
        CameraImpl controller(world.map->Width(),world.map->Height());
        ConfigureWorldCamera(controller,*world.map,{0,0},{float(width),float(height)},&center,260.f);
        const auto& camera=controller.View();
        draw::TerrainFrame frame;
        frame.time=time;
        frame.focusDistance=controller.EyeRange();
        Require(target.Draw(renderer,library,pool.resources,gpu,*world.terrain,*world.environment,
                            camera,frame,backdrop),"Draw world view");
        return Readback(renderer,target.Color(),path);
    };
    auto first=drawFrame(output,1.f,0);
    if (output) {
        auto diff=[&](const Snapshot& other) {
            unsigned count=0;
            for (size_t i=0;i<first.size();++i) count+=first[i]!=other[i];
            return count;
        };
        auto repeat=diff(drawFrame(nullptr,1.f,0));
        auto timed=diff(drawFrame(nullptr,2.f,0));
        auto moved=diff(drawFrame(nullptr,1.f,16.f));
        std::printf("Changed RGB pixels repeat %u time %u pan %u\n",repeat,timed,moved);
        Require(!repeat && moved>width*height/10,"Repeat or pan test");
    }
}
} // namespace terrainframe

int main(int argc,char** argv) {
    using namespace terrainframe;
    if (argc<5) return 2;
    bool assets=!std::strcmp(argv[3],"--assets"),check=!std::strcmp(argv[3],"--check");
    if (argc>5 && !(assets || check)) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Archive files(argv[1],argv[2]);
        std::unique_ptr<Display> display;
        gal::DeviceD3D9* renderer=nullptr;
        if (!assets) {
            display=std::make_unique<Display>();
            renderer=&display->Open();
        }
        for (int i=4;i<argc;++i) {
            World world(argv[i]);
            world.Inspect();
            if (renderer) Render(world,*renderer,check?nullptr:argv[3]);
            else { Textures validate(world,false); }
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr,"Terrain frame failed at %s\n",error.what());
        return 1;
    }
    return 0;
}
