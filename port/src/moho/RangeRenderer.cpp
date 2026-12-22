#include "RangeRenderer.h"
#include "SimVectorCount.h"

namespace Moho {
namespace {
gpg::Vector4 Color(unsigned argb) {
    constexpr float scale=.003921f;
    return {float((argb>>16)&255)*scale,float((argb>>8)&255)*scale,
            float(argb&255)*scale,float(argb>>24)*scale};
}
} // namespace

RangeRenderer::~RangeRenderer() { Reset(); }

void RangeRenderer::Reset() {
    indices.reset();
    for (auto& buffer:instances) buffer.reset();
    geometry.reset();
    format.reset();
    vertexCount=indexCount=0;
    quad.sheet.reset();
}

void RangeRenderer::Define(const std::string& name,const EntityCategory& categories,
                           unsigned normal,unsigned selected,unsigned rollover,
                           draw::Point2 inner,draw::Point2 outer,bool cutout) {
    RangeFilter filter{name,categories,Color(normal),Color(selected),Color(rollover),inner,outer,cutout};
    auto at=filters.lower_bound(name);                                         // 0x9f2c50
    if (at==filters.end() || name<at->first) {
        CheckFilterCount(filters.size());
        at=filters.try_emplace(at,name);
    }
    at->second=filter;
}

void RangeRenderer::Insert(std::size_t at,const RangeFilter& filter) {
    if (at>active.size()) throw std::out_of_range("range filter index");
    RangeFilter saved=filter;
    if (active.size()==active.capacity())
        active.reserve(SimVectorAppendCapacity<0x90>(active.size()));
    active.insert(active.begin()+at,saved);
}

void RangeRenderer::SetActive(const std::vector<std::string>& names) {
    // The active list is a snapshot. Repeated names keep their order and a
    // later redefinition takes effect on the next selection.
    active.clear();
    for (const auto& name:names) {
        auto at=filters.find(name);
        if (at==filters.end()) continue;
        if (active.size()==active.capacity()) Insert(active.size(),at->second);
        else active.push_back(at->second);
    }
}
} // namespace Moho
