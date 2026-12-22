#pragma once
#include "UserMesh.h"
#include "gpg/GraphicsDevice.h"
#include <array>

namespace Moho::draw {

// A group shares its SCM, material set, animation mode and light count.
// The original keeps six dynamic buffer sets for each allocation.
class UnitStreams {
    using Buffer=std::shared_ptr<gpg::gal::VertexBuffer>;
    struct Slot {
        Buffer instances;
        std::vector<Buffer> uv;
    };
    std::array<Slot,6> slots;
    std::vector<unsigned char> instanceBytes;
    std::vector<std::vector<gpg::Vector4>> uvData;
    std::vector<const UserMesh*> previous;
    const UserMesh* const* first=nullptr;
    std::shared_ptr<RScmResource> source;
    bool skinned=false;
    unsigned slot=0,stride=0,lastTick=0;
    float lastFraction=0;

    bool Reserve(gpg::gal::Device&,const UserMesh&,unsigned,unsigned,unsigned,bool,
                 const std::vector<bool>&);                                  // 0x9ecde0
public:
    void Reset();                                                             // 0x9ecac0
    bool Prepare(gpg::gal::Device&,const std::vector<const UserMesh*>& group,
                 const std::vector<bool>& animateUV,bool animated=true,unsigned lights=0);
    Buffer instances;
    std::vector<Buffer> uv;
    std::vector<SkinMatrix> palette;
    unsigned count=0,bones=0,capacity=0,perBatch=0;
};

gpg::Vector4 UnitUV(const STIUVManipulators&,unsigned material,float fraction); // 0x9ec0a0
} // namespace Moho::draw
