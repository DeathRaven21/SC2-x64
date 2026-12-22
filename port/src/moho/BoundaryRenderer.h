#pragma once
#include "DrawMath.h"
#include "FrameQuad.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/Rect.h"
#include <cstring>

namespace Moho::draw {
struct BoxRenderer {
    BoxRenderer()=default;                                                      // 0x9ce490
    virtual ~BoxRenderer() { Reset(); }                                         // 0x9ce4c0, 0x9ce4e0

    void Reset() {                                                              // 0x9ceb50
        indices.reset();
        geometry.reset();
        instances.reset();
        format.reset();
    }
    template<class Renderer,class Library>
    void Initialize(Renderer& renderer,Library& shaders) {                      // 0x9ce600
        Reset();
        format=renderer.GetVertexFormat(16);
        geometry=renderer.CreateVertexBuffer({2,16,20,1});
        if (!geometry || !UploadVertices()) return;
        instances=renderer.CreateVertexBuffer({3,10,16,2});
        next=0;
        indices=renderer.CreateIndexBuffer(gpg::gal::IndexBufferContext(72));
        if (!indices || !UploadIndices()) return;
        program=shaders.GetProgram("/effects/stencil.hlsl","Range",{},"RangeFrontState",16,true,true);
        const auto& states=shaders.Presets().renderStates;
        auto i=states.find("RangeBackState");
        back=i==states.end()?nullptr:&i->second;
    }
    template<class Renderer,class Library>
    void Draw(Renderer& renderer,Library& shaders,const gpg::AxisAlignedBox& bounds,
              const gpg::Matrix4& viewProjection) {                             // 0x9ceb80
        auto center=bounds.Center();
        auto half=(bounds.high-bounds.low)*.5f;
        unsigned slot;
        void* dst=Lock(slot);
        if (!dst) return;
        const double r=Sqrt(half.z*half.z+half.y*half.y+half.x*half.x);
        float data[]{center.x,center.z,float(20.+r),float(r)};
        std::memcpy(dst,data,sizeof data);
        instances->Unlock();
        DrawSlot(renderer,shaders,viewProjection,slot);
    }

    std::shared_ptr<gpg::gal::VertexFormat> format;
    std::shared_ptr<gpg::gal::VertexBuffer> geometry,instances;
    unsigned next=0;
    std::shared_ptr<gpg::gal::IndexBuffer> indices;
    int program=-1;
    const ShaderStates* back=nullptr;
private:
    bool UploadVertices() {
        // The outer shell extends 20 units above and below the inner shell.
        static constexpr float vertices[16][5]{
            {-1,-5020,-1,1,0},{1,-5020,-1,1,0},{1,-5020,1,1,0},{-1,-5020,1,1,0},
            {-1, 5020,-1,1,0},{1, 5020,-1,1,0},{1, 5020,1,1,0},{-1, 5020,1,1,0},
            {-1,-5000,-1,0,1},{1,-5000,-1,0,1},{1,-5000,1,0,1},{-1,-5000,1,0,1},
            {-1, 5000,-1,0,1},{1, 5000,-1,0,1},{1, 5000,1,0,1},{-1, 5000,1,0,1},
        };
        void* dst=geometry->Lock(0,0,0);
        if (!dst) return false;
        std::memcpy(dst,vertices,sizeof vertices);
        geometry->Unlock();
        return true;
    }
    bool UploadIndices() {
        static constexpr uint16_t faces[]{
            4,1,0, 1,4,5, 5,2,1, 2,5,6, 6,3,2, 3,6,7,
            0,3,7, 7,4,0, 7,5,4, 7,6,5, 0,2,3, 0,1,2,
        };
        uint16_t all[72];
        for (unsigned i=0;i<36;++i) {
            all[i]=faces[i];
            all[36+i]=faces[i]+8;
        }
        void* dst=indices->Lock(0,0,0);
        if (!dst) return false;
        std::memcpy(dst,all,sizeof all);
        indices->Unlock();
        return true;
    }
    void* Lock(unsigned& slot) {                                                // 0x9cee90
        using Buffer=gpg::gal::VertexBuffer;
        if (!instances) return nullptr;
        // A failed discard still consumes slot zero. A failed append does not advance.
        if (next+1>=10) {
            slot=0;
            next=1;
            return instances->Lock(0,16,Buffer::Discard);
        }
        void* dst=instances->Lock(next*16,16,Buffer::NoOverwrite);
        if (dst) slot=next++;
        return dst;
    }
    template<class Renderer,class Library>
    void DrawSlot(Renderer& renderer,Library& shaders,const gpg::Matrix4& vp,
                  unsigned slot) const {                                        // 0x9cecb0
        shaders.SetViewProjection(vp);
        renderer.SetLayout(format);
        renderer.SetVertexBuffer(0,geometry,1,0);
        renderer.SetVertexBuffer(1,instances,1,slot);
        renderer.SetIndexBuffer(indices);
        if (program!=-1) shaders.SetProgram(program);
        renderer.DrawIndexed({4,16,72,0,0});
        if (back) shaders.ApplyRenderStates(*back);
        renderer.DrawIndexed({4,16,72,0,0});
    }
};

struct BoundaryRenderer {
    BoundaryRenderer()=default;                                                 // 0x9ce240
    virtual ~BoundaryRenderer()=default;                                        // 0x9ce270, 0x9ce290
    void Reset() { box.Reset();quad.Reset(); }                                  // 0x9ce310
    template<class Renderer,class Library>
    void Initialize(Renderer& renderer,ID3DDeviceResources& resources,Library& shaders) {
        box.Initialize(renderer,shaders);                                       // 0x9ce2f0
        quad.Initialize(resources,shaders);
    }
    template<class Renderer,class Device,class Library,class Constants>
    void Draw(Renderer& renderer,Device& device,Library& shaders,Constants& constants,
              const gpg::Rect2i& playable,const gpg::Matrix4& viewProjection) {  // 0x9ce350
        renderer.GetPipelineState();
        gpg::AxisAlignedBox bounds{{float(playable.x0),-1024,float(playable.y0)},
                                   {float(playable.x1), 1024,float(playable.y1)}};
        renderer.Clear(false,false,true,~0u,1.f,0);
        box.Draw(renderer,shaders,bounds,viewProjection);
        constants.GlobalColor({0,0,0,1});
        quad.Draw(device,shaders,"BoundaryFrameState");
    }
    BoxRenderer box;
    FrameQuad quad;
};
} // namespace Moho::draw
