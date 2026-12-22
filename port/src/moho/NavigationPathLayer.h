#pragma once
#include "CommandPath.h"
#include "SimVectorCount.h"
#include <algorithm>
#include <memory>
#include <vector>

namespace gpg { class Stream; }
namespace Moho {
struct NavigationPathLayer {
    std::vector<std::uint8_t> bytes;
    PathGrid grid;
    // A local layer retains the original source across path service clears.
    // A second crop replaces the first and still refers to the full source.
    std::shared_ptr<NavigationPathLayer> source;
    void Diffuse(unsigned passes,float distance,float scale,float limit);      // 0xb54f90
    bool Read(gpg::Stream&);                                                  // 0xb55630
    bool Load(const char* name);                                              // 0xb554b0
    NavigationPathLayer(unsigned w,unsigned h)
        : bytes(std::size_t(w)*h),grid{std::uint16_t(w),std::uint16_t(h),{},bytes.data()} {}
};

// 0xb4f0b0 / 0xb4f1b0. The increment is based on the current size,
// including when a preceding shrink has left spare storage.
inline void ResizePathLayers(std::vector<std::shared_ptr<NavigationPathLayer>>& layers,
                             std::size_t count,std::shared_ptr<NavigationPathLayer> fill={}) {
    if (count>layers.capacity())
        layers.reserve(std::max(SimVectorCount<4>(count),SimVectorAppendCapacity<4>(layers.size())));
    layers.resize(count,fill);
}
} // namespace Moho
