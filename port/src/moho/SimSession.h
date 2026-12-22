#pragma once
#include "TransformReflect.h"
#include <string>
#include <vector>

namespace Moho {
class CDiskWatchHost;
class IEffectManager;
class Sim;
struct ResourceFactoryHost;

// The launch record at +0x9c points at the map prop list. Its original
// pointer is process-local. The map loader supplies native records here.
struct SimInitialProp {
    std::string name;
    VTransform transform{{1,0,0,0},{}};
    float scale=1;
    bool flag=true;

    SimInitialProp()=default;
    SimInitialProp(std::string,VTransform={{1,0,0,0},{}},float=1.f,bool=true);
    SimInitialProp(const SimInitialProp&);
    SimInitialProp& operator=(const SimInitialProp&);
    SimInitialProp(SimInitialProp&&) noexcept=default;
    SimInitialProp& operator=(SimInitialProp&&) noexcept=default;
};

struct SimSessionOptions {
    CDiskWatchHost* watch=nullptr;
    ResourceFactoryHost* resources=nullptr;
    void (*wait)(unsigned milliseconds)=nullptr;
    IEffectManager* effects=nullptr;
    // An explicit list, including an empty one, overrides the map records.
    const std::vector<SimInitialProp>* props=nullptr;
    void (*createProp)(Sim&,const SimInitialProp&)=nullptr;
    bool noProps=false;
};
} // namespace Moho
