#pragma once
#include <memory>
#include <string>

namespace gpg::gal { class Renderer; class Texture; }

namespace Moho {
class CD3DDevice;
struct ID3DRenderTarget;
struct ID3DTextureSheet;

namespace draw {
void WriteFrameBitmap(gpg::gal::Renderer&,const std::shared_ptr<gpg::gal::Texture>&,
                      const std::string& filename);

struct FrameDump {
    static FrameDump& Get();
    static void Capture(CD3DDevice&,ID3DRenderTarget*);

    int remaining=0;                                                          // 0x18c98ac
    int outputFrameNumber=0;                                                  // 0x18ca568
    float rate=30;                                                            // 0x15268e4
    std::string stamp,directory;                                              // 0x1529f60,0x1529f7c
    bool Active() const { return remaining!=0; }                              // 0x9fd740
    std::string NextName();
    bool BeginFrame() {
        if (!Active()) return false;
        if (remaining>0) --remaining;
        return true;
    }

    template<class Device,class Target,class Sheet,class Write>
    void Submit(Device& device,Target& target,std::shared_ptr<Sheet>& scratch,Write write) { // 0x9fd750
        if (!BeginFrame()) return;
        auto* renderer=device.GetRenderer();
        device.Stretch(*device.HeadColor(0),target,nullptr,nullptr,true);
        scratch=device.GetResources()->Readback(target,scratch);
        auto filename=NextName();
        if (renderer && scratch) write(*renderer,scratch->GetTexture(),filename);
    }
};
} // namespace draw
} // namespace Moho
