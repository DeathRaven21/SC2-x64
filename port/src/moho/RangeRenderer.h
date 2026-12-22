#pragma once
#include "DrawMath.h"
#include "EntityCategory.h"
#include "FrameQuad.h"
#include "ShaderBindings.h"
#include <array>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace Moho {
struct RangeFilter {
    std::string name;
    EntityCategory categories;
    gpg::Vector4 normal{},selected{},rollover{};
    draw::Point2 inner{},outer{};
    bool cutout=false;
};

class RangeRenderer {
public:
    RangeRenderer()=default;                                                   // 0x9f0370
    virtual ~RangeRenderer();                                                  // 0x9f0450, 0x9f04a0
    void Reset();                                                              // 0x9f12a0
    template<class Render>
    void Initialize(Render& device,ID3DDeviceResources& resources,ShaderBindings& shaders) { // 0x9f0690
        Reset();
        format=device.GetVertexFormat(16);
        vertexCount=75;
        indexCount=333;
        geometry=device.CreateVertexBuffer({2,vertexCount,20,1});
        for (auto& stream:instances) stream=device.CreateVertexBuffer({3,100,16,2});
        nextInstance=0;
        indices=device.CreateIndexBuffer(gpg::gal::IndexBufferContext(indexCount));
        Prepare(resources,shaders);
    }
    void Define(const std::string& name,const EntityCategory& categories,
                unsigned normal,unsigned selected,unsigned rollover,
                draw::Point2 inner,draw::Point2 outer,bool cutout);             // 0x9f1420
    void SetActive(const std::vector<std::string>& names);                     // 0x9f17e0
    void Insert(std::size_t at,const RangeFilter&);                            // 0x9f3700
    static void CheckFilterCount(std::size_t n) {                              // 0x9f4140
        if (n>=0x1745d16u) throw std::length_error("map/set<T> too long");
    }

    std::map<std::string,RangeFilter> filters;
    std::vector<RangeFilter> active;
    unsigned vertexCount=0,indexCount=0,pass=0;
    std::shared_ptr<gpg::gal::VertexFormat> format;
    std::shared_ptr<gpg::gal::VertexBuffer> geometry;
    std::shared_ptr<gpg::gal::IndexBuffer> indices;
    unsigned nextInstance=0;
    std::array<std::shared_ptr<gpg::gal::VertexBuffer>,32> instances;
    std::array<std::shared_ptr<gpg::gal::RenderTarget>,2> targets;
    draw::FrameQuad quad;
    int featherOut=-1,featherIn=-1,blend=-1;
    ShaderBinding sourceMap;
private:
    void Prepare(ID3DDeviceResources&,ShaderBindings&);
};

inline void SetOverlayFilter(RangeRenderer& renderer,const std::string& name,
                             const EntityCategory& categories,unsigned normal,unsigned selected,
                             unsigned rollover,draw::Point2 inner,draw::Point2 outer,bool cutout) {
    renderer.Define(name,categories,normal,selected,rollover,inner,outer,cutout); // 0xa04df0
}
} // namespace Moho
