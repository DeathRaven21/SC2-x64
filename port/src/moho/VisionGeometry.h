#pragma once
#include "VisionDB.h"
#include "ShaderBindings.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/GraphicsDevice.h"
#include "gpg/PipelineState.h"
#include "gpg/RenderTargets.h"
#include "gpg/VertexFormat.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace Moho::draw {

// The inner disk is opaque. A second ring fades to zero over FogIntel.z.
// Both rings are shared by all instances, including circles smaller than
// the shrink distance. In that case the shader receives a negative radius.
class VisionGeometry {
    using VB=gpg::gal::VertexBuffer;
    static constexpr unsigned sides=25,vertices=2*sides+1,indices=9*sides;
    static constexpr unsigned capacity=100;
    std::shared_ptr<gpg::gal::VertexFormat> layout;
    std::shared_ptr<VB> disk;
    std::shared_ptr<gpg::gal::IndexBuffer> triangles;
    std::array<std::shared_ptr<VB>,16> instances;
    unsigned cursor=0;
    int program=-1;
public:
    VisionGeometry()=default;                                                 // 0xa1cb80
    ~VisionGeometry() { Reset(); }                                            // 0xa1cbf0, 0xa1cc10
    VisionGeometry(const VisionGeometry&)=delete;
    VisionGeometry& operator=(const VisionGeometry&)=delete;

    void Reset() {                                                            // 0xa1d320
        triangles.reset();
        for (auto& vb:instances) vb.reset();
        disk.reset();
        layout.reset();
        cursor=0;
        program=-1;
    }

    template<class Renderer>
    bool Initialize(Renderer& renderer,ShaderBindings& shaders) {             // 0xa1cd10
        Reset();
        layout=renderer.GetVertexFormat(17);
        disk=renderer.CreateVertexBuffer({2,vertices,16,1});
        if (!layout || !disk) return false;
        for (auto& vb:instances) {
            vb=renderer.CreateVertexBuffer({3,capacity,12,2});
            if (!vb) return false;
        }
        triangles=renderer.CreateIndexBuffer(gpg::gal::IndexBufferContext(indices));
        if (!triangles) return false;
        auto* v=static_cast<gpg::Vector4*>(disk->Lock(0,0,0));
        if (!v) return false;
        // 0x13b69d0 is a rounded single. The angular product is extended
        // until each component of the unit vector is stored.
        constexpr float step=.25132739543914795f;
        for (unsigned i=0;i<sides;++i) {
            const double angle=double(step)*i;
            const float x=float(std::cos(angle)),y=float(std::sin(angle));
            v[i]={x,y,1,0};
            v[sides+i]={x,y,0,1};
        }
        v[2*sides]={0,0,1,0};
        disk->Unlock();

        auto* p=static_cast<std::uint16_t*>(triangles->Lock(0,0,0));
        if (!p) return false;
        for (unsigned i=0;i<sides;++i) {
            const auto next=(i+1)%sides;
            *p++=2*sides;    *p++=i; *p++=next;
            *p++=next;       *p++=i; *p++=next+sides;
            *p++=next+sides; *p++=i; *p++=i+sides;
        }
        triangles->Unlock();
        program=shaders.GetProgram("/effects/stencil.hlsl","Vision",{},"VisionState",17,true,true);
        return program!=-1;
    }

    template<class Renderer>
    void Draw(Renderer& renderer,ShaderBindings& shaders,const VisionDB& db,
              float fraction,float shrink,float feather,
              const std::shared_ptr<gpg::gal::RenderTarget>& target) {        // 0xa1d430
        gpg::fastvector_n<VisionDB::Circle,250> circles;
        db.Collect(circles,fraction);
        for (auto& c:circles) c.radius-=shrink*feather;

        renderer.GetPipelineState()->ClearTextures();
        renderer.SetOutput({target,nullptr,~0u,~0u});
        renderer.Clear(true,false,false,0,1.f,0);
        renderer.SetLayout(layout);
        renderer.SetIndexBuffer(triangles);
        static_assert(sizeof(VisionDB::Circle)==12);
        for (unsigned i=0;i<circles.size();i+=capacity) {
            const unsigned count=(std::min)(capacity,unsigned(circles.size())-i);
            const unsigned bytes=count*sizeof(VisionDB::Circle);
            auto& vb=instances[cursor];
            void* p=vb->Lock(0,bytes,VB::Discard);
            if (!p) continue;
            std::memcpy(p,circles.begin()+i,bytes);
            vb->Unlock();
            renderer.SetVertexBuffer(0,disk,count,0);
            renderer.SetVertexBuffer(1,vb,1,0);
            if (program!=-1) shaders.SetProgram(program);
            renderer.DrawIndexed({4,vertices,indices,0,0});
            cursor=(cursor+1)%instances.size();
        }
    }
};
} // namespace Moho::draw
