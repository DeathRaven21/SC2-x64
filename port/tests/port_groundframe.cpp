#include "stock_world_input.h"
#include "terrain_frame_native.h"
#include "../src/moho/GroundDecals.h"

namespace groundframe {
using namespace terrainframe;
gal::DeviceD3D9* renderer;
CD3DDeviceResources* device;
const char* output;

struct Geometry final : draw::SceneGeometry {
    draw::GroundDecals decals;
    bool enabled=false;
    Geometry(Library& library,const TerrainMesh& terrain):decals(*renderer,library,*device,terrain) {}
    bool ProjectDecals(const draw::Camera& camera,unsigned head,draw::TerrainTargets& targets) override {
        return enabled && decals.ProjectDecals(camera,head,targets);
    }
    void Depth(const draw::Camera&,gal::RenderTarget*,bool,unsigned) override {}
    void Opaque(const draw::Camera&,const draw::TerrainTargets&) override {}
    void Blended(const draw::Camera&,const draw::TerrainTargets&) override {}
};

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame dimensions");
    unsigned count=0;
    for (size_t i=0;i<a.size();++i) count+=a[i]!=b[i];
    return count;
}

// Compare in screen space independently of shader UVs. Every changed pixel
// must fall in a decal's projected volume, including a two-pixel raster margin.
void CheckSites(const draw::Camera& camera,const std::vector<draw::Box3f>& sites,
                const Snapshot& before,const Snapshot& after) {
    std::vector<bool> mask(width*height);
    unsigned visible=0,marked=0,outside=0;
    for (const auto& box:sites) {
        int left=width,top=height,right=-1,bottom=-1;
        for (int i=0;i<8;++i) {
            auto pos=box.center;
            const float extent[]{box.extent.x,box.extent.y,box.extent.z};
            for (int j=0;j<3;++j)
                pos=pos+box.axis[j]*((i&(1<<j)) ? extent[j] : -extent[j]);
            auto p=camera.Project(pos);
            left=std::min(left,int(std::floor(p.x))-2);
            top=std::min(top,int(std::floor(p.y))-2);
            right=std::max(right,int(std::ceil(p.x))+2);
            bottom=std::max(bottom,int(std::ceil(p.y))+2);
        }
        bool full=left>=0 && top>=0 && right<int(width) && bottom<int(height);
        visible+=full;
        left=std::max(left,0);
        right=std::min(right,int(width)-1);
        top=std::max(top,0);
        bottom=std::min(bottom,int(height)-1);
        unsigned hits=0;
        for (int y=top;y<=bottom;++y) for (int x=left;x<=right;++x) {
            unsigned at=y*width+x;
            mask[at]=true;
            hits+=before[at]!=after[at];
        }
        marked+=full && hits>0;
    }
    for (unsigned i=0;i<mask.size();++i) outside+=!mask[i] && before[i]!=after[i];
    std::printf("Sites %u marked %u outside %u\n",visible,marked,outside);
    Require(visible>0 && marked==visible && !outside,"Projected decal coverage");
}

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    World world("SC2_MP_001");
    Library library;
    TerrainRenderData gpu;
    Require(gpu.Upload(*world.terrain,*renderer,*device,library),"Terrain upload");
    draw::TerrainView target;
    Require(target.Resize(*renderer,width,height),"Targets");
    Geometry geometry(library,*world.terrain);
    auto& decals=geometry.decals;
    unsigned added=0,removed=0;
    SimFrame replay;
    std::vector<draw::Box3f> sites;
    client.onFrame=[&](const SimFrame& f) {
        added+=unsigned(f.mAddedDecals.size());
        removed+=unsigned(f.mRemovedDecals.size());
        for (const auto& d:f.mAddedDecals) {
            Require(d.mTextures[0]=="/textures/splats/mass_marker.dds" &&
                    d.mTextures[1].empty(),"Unexpected marker material");
            draw::GroundDecalMesh projection;
            Require(projection.Project(d,*world.terrain),"Marker failed to intersect terrain");
            sites.push_back(projection.box);
            replay.mAddedDecals.push_back(d);
        }
        Require(decals.Apply(f),"Decal update");
    };
    while (sim.mTick<10) client.Advance();
    client.onFrame={};
    const auto& c=decals.Counts();
    std::printf("Tick %d added %u removed %u retained %u groups %u uploads %u\n",
                sim.mTick,added,removed,c.retained,c.groups,c.uploads);
    Require(added==72 && removed==0 && c.retained==72 && c.groups==1 && c.uploads==1,
            "Missing initial markers");
    for (int i=0;i<3000 && !decals.Ready();++i) Sleep(2);
    Require(decals.Ready(),"Deferred decal texture timeout");
    draw::TerrainFrame frame;
    frame.time=sim.mTick*.1f;
    CameraImpl controller(world.map->Width(),world.map->Height());
    auto view=[&](float x,float z,float zoom,const char* path) {
        gpg::Vector3 center{x,world.map->SurfaceHeight(x,z),z};
        ConfigureWorldCamera(controller,*world.map,{0,0},{float(width),float(height)},&center,zoom);
        frame.focusDistance=controller.EyeRange();
        auto capture=[&](bool enabled,const char* destination=nullptr) {
            geometry.enabled=enabled;
            Require(target.Draw(*renderer,library,*device,gpu,*world.terrain,*world.environment,
                                controller.View(),frame,backdrop,{},&geometry),"Terrain composition");
            Require(decals.Good(),"Decal composition");
            return Readback(*renderer,target.Color(),destination);
        };
        auto base=capture(false);
        auto image=capture(true,path);
        auto repeat=capture(true);
        unsigned delta=Changed(image,base),drift=Changed(image,repeat);
        std::printf("Focus %.1f %.1f zoom %.1f visible %u draws %u indices %u diffuse %u normal %u both %u\n",
                    x,z,zoom,c.visible,c.draws,c.indices,c.diffuse,c.normal,c.both);
        std::printf("Changed %u repeat %u\n",delta,drift);
        Require(c.visible==1 && c.draws==1 && c.indices==834 && c.diffuse==1 && !c.normal && !c.both,
                "Stock marker batch");
        Require(delta>100 && !drift,"Unstable marker projection");
        CheckSites(controller.View(),sites,base,image);
        if (path) return;
        // Synthetic frame deltas over the original records. Keep the camera,
        // clock and shader state fixed while replacing the last resident leaf.
        SimFrame erase;
        erase.mTick=sim.mTick+1;
        for (const auto& d:replay.mAddedDecals) erase.mRemovedDecals.push_back(d.mId);
        Require(decals.Apply(erase) && !c.retained && c.groups==1,"Erase received markers");
        auto off=Changed(base,capture(true));
        Require(!c.draws && !c.visible,"Empty group still submitted");
        replay.mTick=erase.mTick+1;
        Require(decals.Apply(replay) && c.retained==72 && c.groups==1 && c.uploads==2,
                "Repopulate marker group");
        auto on=Changed(image,capture(true));
        std::printf("Synthetic removal delta %u restored delta %u\n",off,on);
        Require(!off && !on,"Marker replay changed frame");
    };
    view(663,342,170,output);
    view(512,512,700,nullptr);
    library.Verify();
}
} // namespace groundframe

int main(int argc,char** argv) {
    using namespace groundframe;
    if (argc!=4) return 2;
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
        return stockskirmish::Run(false,Observe,argv[1],argv[2],device);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Ground decal frame check failed at %s\n",e.what());
        return 1;
    }
}
