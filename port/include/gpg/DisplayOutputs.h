#pragma once
#include "RenderTargets.h"
#include <vector>

struct IDXGISwapChain;

namespace gpg::gal {

// Device-owned array in display head order. Each entry retains its back
// buffer and depth surface independently of the currently selected output.
class DisplayOutputs {
    std::unique_ptr<OutputContext[]> heads_;
public:
    void Initialize(IDirect3DDevice9*, unsigned headCount, DrawCommands9&);
    void Initialize(ID3D10Device*, const std::vector<IDXGISwapChain*>&, OutputContext& current);
    OutputContext& Get(unsigned i) { return heads_[i]; }             // 0xb9bd20, 0xbb05d0
    const OutputContext& Get(unsigned i) const { return heads_[i]; } // 0xb9bd40, 0xbb05e0
    void Reset() { heads_.reset(); }                               // 0xb9f060
};

} // namespace gpg::gal
