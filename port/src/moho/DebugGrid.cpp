#include "DebugGrid.h"
#include "AiReconDB.h"
#include "BuildOccupancy.h"
#include "Camera.h"
#include "DrawCull.h"
#include "HeightMap.h"
#include "IntelGrid.h"
#include "Sim.h"
#include "SimArmy.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
using Color=draw::DebugDraw::Color;
using Vec=gpg::Vector3;

Color GridColor(int level) {
    switch (level) {
        case 0: return 0xffffffff;
        case 1: return 0xffff0000;
        case 2: return 0xff00ff00;
        default: return 0xff0000ff;
    }
}

struct DebugTiles {
    const HeightMap& map;
    const draw::Camera& camera;
    draw::DebugDraw& out;

    unsigned ActivePlanes() const { return (1u<<(camera.world.planes.size()&31))-1; }

    gpg::AxisAlignedBox Bounds(int x,int z,int size) const {
        int lod=0;
        for (int n=size-1;n && lod<map.LevelCount();n>>=1) ++lod;
        const auto range=map.Range(x>>lod,z>>lod,lod);
        return {{float(x),range.low*(1.f/128),float(z)},
                {float(std::min(x+size,map.Width()-1)),range.high*(1.f/128),
                 float(std::min(z+size,map.Height()-1))}};
    }

    void Line(int x,int z,int count,bool across,Color color) const {           // 0x730e10
        float dx=across ? 1.f : 0.f,dz=across ? 0.f : 1.f;
        while (count>10) {
            count/=10;
            dx*=10.f;
            dz*=10.f;
        }
        auto h=map.View();
        float u=float(x),v=float(z);
        Vec last{u,float(h.Sample(u,v)),v};
        for (int i=0;i<count;++i) {
            u+=dx;
            v+=dz;
            if (u>h.width-1 || v>h.height-1) break;
            Vec next{u,float(h.Sample(u,v)),v};
            out.Line(last,next,color);
            last=next;
        }
    }

    void Quad(int x,int z,int step,Color color) const {
        // The terrain sample is clipped at an edge. The footprint of an
        // oversized radar cell still extends by the full step.
        auto h=map.View();
        out.AddQuad(h.Point(x+step,z),h.Point(x+step,z+step),h.Point(x,z+step),h.Point(x,z),color);
    }

    void Mask(int x,int z,int endX,int endZ,const gpg::BitArray2D& mask,Color color) const { // 0x7326a0
        for (int j=z;j<std::min(endZ,mask.mHeight);++j)
            for (int i=x;i<std::min(endX,mask.mWidth);++i)
                if (mask.mBits[std::size_t(j)*mask.mStride+(i>>5)]&(1u<<(i&31)))
                    Quad(i,j,1,color);
    }

    void Grid(int x,int z,int level,int xLevel,int zLevel,unsigned planes,
              const BuildOccupancy* masks) const {                            // 0x730f90
        int size=draw::GridStep(level);
        const auto box=Bounds(x,z,size);
        if (!draw::Cull(camera.world,box,planes)) return;
        if (level) {
            auto center=box.Center();
            auto s=camera.scaled;
            float distance=((s.z*center.z+s.y*center.y)+s.x*center.x)+s.w;
            float limit=level==1 ? 75.f : level==2 ? 500.f : std::numeric_limits<float>::infinity();
            if (distance<limit) {
                int step=draw::GridStep(level-1);
                // Keep the inherited colors along the two outer edges.
                for (int j=z;j<z+size && j<map.Height()-1;j+=step)
                    for (int i=x;i<x+size && i<map.Width()-1;i+=step)
                        Grid(i,j,level-1,i==x ? xLevel : level-1,j==z ? zLevel : level-1,
                             planes,masks);
                return;
            }
        }
        Line(x,z,size,true,GridColor(zLevel));
        Line(x,z,size,false,GridColor(xLevel));
        if (!masks) return;
        int endX=std::min(x+size,map.Width()-1),endZ=std::min(z+size,map.Height()-1);
        if (masks->reserved) Mask(x,z,endX,endZ,*masks->reserved,0x807f7f00);
        Mask(x,z,endX,endZ,masks->ground,0x8000ff00);
        Mask(x,z,endX,endZ,masks->water,0x800000ff);
    }

    void Coverage(int x,int z,int size,std::shared_ptr<CIntelGrid> grid,Color color) const { // 0x732a10
        int step=grid->Step();
        int endX=std::min(grid->Width(),(x+size+step-1)/step);
        int endZ=std::min(grid->Height(),(z+size+step-1)/step);
        for (int j=z/step;j<endZ;++j)
            for (int i=x/step;i<endX;++i)
                if (grid->Cell(i,j)) Quad(i*step,j*step,step,color);
    }

    void Radar(int x,int z,int size,unsigned planes,IAiReconDB& recon) const { // 0x7315d0
        if (!draw::Cull(camera.world,Bounds(x,z,size),planes)) return;
        if (size>32) {
            int half=size/2;
            Radar(x,z,half,planes,recon);
            Radar(x+half,z,half,planes,recon);
            Radar(x,z+half,half,planes,recon);
            Radar(x+half,z+half,half,planes,recon);
            return;
        }
        constexpr Color colors[]={0x800000ff,0x800000ff,0x8000ff00,0x80ffff00,
                                  0x80ff0000,0x80ff00ff,0x80ff00ff,0x80ff80ff};
        for (int i=0;i<8;++i) {
            auto type=EIntel(i+1);
            if (i<2 && !recon.Grid(type)) continue;
            auto grid=recon.Grid(type);
            if (grid) Coverage(x,z,size,grid,colors[i]);                       // 0x731ba0
        }
    }
};
} // namespace

void RDebugGrid::Draw(Sim& sim) {
    auto& out=sim.PendingDraw();
    auto* camera=sim.DebugCamera();
    if (!camera || !sim.mMap) return;
    const auto& h=sim.mMap->Heights();
    DebugTiles tiles{h,*camera,out};
    int level=0;
    while (draw::GridStep(level)<std::max(h.Width()-1,h.Height()-1)) ++level;
    tiles.Grid(0,0,level,level,level,tiles.ActivePlanes(),sim.mOccupancy);
}

void RDebugRadar::Draw(Sim& sim) {
    auto& out=sim.PendingDraw();
    auto* camera=sim.DebugCamera();
    if (!camera || !sim.mMap || sim.mArmies.empty() || !sim.mArmies.front()) return;
    auto* recon=sim.mArmies.front()->GetRecon();
    if (!recon) return;
    const auto& h=sim.mMap->Heights();
    DebugTiles tiles{h,*camera,out};
    int step=std::min(h.Width()-1,h.Height()-1);
    for (int z=0;z<h.Height()-1;z+=step)
        for (int x=0;x<h.Width()-1;x+=step)
            tiles.Radar(x,z,step,tiles.ActivePlanes(),*recon);
}

void RegisterGridOverlays() {
    RegisterDebugOverlay<RDebugGrid>("RDebugGrid",".?AVRDebugGrid@Moho@@","Grid","Display the world grid");
    RegisterDebugOverlay<RDebugRadar>("RDebugRadar",".?AVRDebugRadar@Moho@@","Radar","Display the world radar");
}
} // namespace Moho
