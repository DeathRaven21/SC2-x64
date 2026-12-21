#include "terrain_frame_native.h"
#include "../src/moho/GroundDecals.h"

namespace atlasframe {
using namespace terrainframe;
struct Geometry final : draw::SceneGeometry {
    draw::GroundDecals decals;
    draw::GroundDecalAtlas& atlas;
    Geometry(gal::DeviceD3D9& r,Library& library,Textures& pool,World& world,
             draw::GroundDecalAtlas& atlas)
        :decals(r,library,pool.resources,*world.terrain),atlas(atlas) {}
    bool ProjectDecals(const draw::Camera& camera,unsigned head,draw::TerrainTargets& targets) override {
        return decals.ProjectDecals(camera,head,targets,atlas);
    }
    void Depth(const draw::Camera&,gal::RenderTarget*,bool,unsigned) override {}
    void Opaque(const draw::Camera&,const draw::TerrainTargets&) override {}
    void Blended(const draw::Camera&,const draw::TerrainTargets&) override {}
};

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    unsigned n=0;
    for (size_t i=0;i<a.size();++i) n+=a[i]!=b[i];
    return n;
}

void Render(gal::DeviceD3D9& renderer,const std::string& name,draw::GroundDecalAtlas& atlas,
            const std::string& output) {
    World world(name);
    Textures pool(world,true);
    Library library;
    TerrainRenderData gpu;
    Require(gpu.Upload(*world.terrain,renderer,pool.resources,library),"Terrain geometry upload");
    draw::TerrainView target;
    Require(target.Resize(renderer,width,height),"Terrain frame targets");
    Geometry geometry(renderer,library,pool,world,atlas);
    CameraImpl controller(world.map->Width(),world.map->Height());
    float x=world.map->Width()*.5f,z=world.map->Height()*.5f;
    float range=260.f;
    // The diffuse-only decals on this map occupy the edges. No vertices
    // project onto the area around the map center.
    if (name=="SC2_D1_101") { x=856; z=1377; range=90; }
    gpg::Vector3 center{x,world.map->SurfaceHeight(x,z),z};
    ConfigureWorldCamera(controller,*world.map,{0,0},{float(width),float(height)},&center,range);
    draw::TerrainFrame frame;
    frame.time=1.f;
    frame.focusDistance=controller.EyeRange();
    auto render=[&](bool enabled,const char* image=nullptr) {
        Require(target.Draw(renderer,library,pool.resources,gpu,*world.terrain,*world.environment,
                            controller.View(),frame,backdrop,{},enabled?&geometry:nullptr),
                "Compose atlas frame");
        Require(geometry.decals.Good(),"Atlas submission");
        return Readback(renderer,target.Color(),image);
    };
    auto bare=render(false);
    auto marked=render(true,output.c_str());
    auto repeat=render(true);
    auto changed=Changed(marked,bare),drift=Changed(marked,repeat);
    unsigned n=0;
    for (auto& r:atlas.Ranges()) n+=r.endIndex-r.firstIndex;
    const auto& c=geometry.decals.Counts();
    std::printf("View %s ranges %zu draws %u indices %u changed %u repeat %u\n",
                name.c_str(),atlas.Ranges().size(),c.draws,c.indices,changed,drift);
    Require(c.draws==atlas.Ranges().size() && c.indices==n && drift==0,"Atlas draw coverage");
    Require(bool(changed)==bool(atlas.Tree().root),"Expected visible atlas");
    library.Verify();
}
void Verify(const std::string& name,gal::DeviceD3D9* renderer,const char* out) {
    auto key=Resolve("/maps/"+name+"/"+name+".decals.bdf");
    draw::GroundDecalAtlas atlas;
    BasicBDFLoadInterface io;
    std::vector<std::string> preloads;
    Require(atlas.Load(io,key.c_str(),&preloads),"Read "+key);
    auto& mesh=atlas.Tree().mesh;
    unsigned textures=0,missing=0;
    if (atlas.Tree().root) {
        for (auto& path:atlas.Textures()) {
            if (path.empty()) continue;
            ++textures;
            if (DISK_GetFileSystem()->Resolve(path.c_str()).empty()) {
                std::printf("Missing atlas texture %s %s\n",name.c_str(),path.c_str());
                ++missing;
            }
        }
    }
    std::printf("Atlas %s vertices %zu indices %zu preload %zu textures %u missing %u\n",
                name.c_str(),mesh.vertexCount,mesh.indexCount,preloads.size(),textures,missing);
    if (renderer) Render(*renderer,name,atlas,std::string(out)+"/"+name+".png");
}
} // namespace atlasframe

int main(int argc,char** argv) {
    using namespace atlasframe;
    if (argc<5) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Archive files(argv[1],argv[2]);
        std::unique_ptr<Display> display;
        gal::DeviceD3D9* renderer=nullptr;
        if (std::strcmp(argv[3],"--assets")) {
            display=std::make_unique<Display>();
            renderer=&display->Open();
        }
        for (int i=4;i<argc;++i) Verify(argv[i],renderer,argv[3]);
    } catch (const std::exception& error) {
        std::fprintf(stderr,"Atlas frame failed at %s\n",error.what());
        return 1;
    }
}
