#pragma once
#include "GameDisplay.h"
#include <vector>

namespace Moho {
// Registration reads the actual device context after creation. The platform
// supplies the anisotropy limit separately from the shared GAL context.
struct GameDisplaySettings {
    using Modes=std::vector<gpg::gal::DisplayMode>;
    std::function<void(unsigned,Modes&)> modes;
    std::function<unsigned()> adapterClass,maxAnisotropy;

    void Attach(gpg::gal::Renderer&,CD3DDevice&);
    void Register(const GameDisplayHost&,bool windowed,bool allowAdapters) const; // 0xc9ce00
    void RegisterSecondary(const GameDisplayHost&,bool windowed,bool allowAdapters) const; // 0xc9f5a0
private:
    void Adapter(lua_State*,unsigned,bool,bool) const;                            // 0xc9ee80, 0xc9f5a0
    void Presets(lua_State*,const GameDisplayHost::Context&) const;              // 0xc9fca0
    void Filtering(lua_State*) const;                                            // 0xca1140
};
} // namespace Moho
