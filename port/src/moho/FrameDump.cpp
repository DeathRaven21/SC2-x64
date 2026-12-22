#include "FrameDump.h"
#include "D3DDevice.h"
#include "gpg/DeviceD3D9.h"
#include "gpg/DeviceD3D10.h"
#include "gpg/Str.h"
#include "gpg/TextureD3D.h"

namespace Moho::draw {
FrameDump& FrameDump::Get() {
    static FrameDump state;
    return state;
}

std::string FrameDump::NextName() {
    int number=outputFrameNumber;
    outputFrameNumber=int(unsigned(number)+1u);
    return gpg::STR_Printf("%s\\SCFrame_%s_%05d.bmp",directory.c_str(),stamp.c_str(),number);
}

void FrameDump::Capture(CD3DDevice& device,ID3DRenderTarget* target) {
    if (!target || !Get().Active()) return;
    static std::shared_ptr<ID3DTextureSheet> scratch;                          // 0x1937318,0x10bae60
    Get().Submit(device,*target,scratch,WriteFrameBitmap);
}

void WriteFrameBitmap(gpg::gal::Renderer& renderer,const std::shared_ptr<gpg::gal::Texture>& texture,
                      const std::string& filename) {
    using namespace gpg::gal;
    if (auto* d9=dynamic_cast<DeviceD3D9*>(&renderer)) {
        if (auto* t=dynamic_cast<TextureAccess9*>(texture.get()))
            d9->Export().Texture(t->SurfaceTexture(),filename,ImageFormat::Bmp,nullptr);
    } else if (auto* d10=dynamic_cast<DeviceD3D10*>(&renderer)) {
        if (auto* t=dynamic_cast<TextureD3D10*>(texture.get()))
            d10->Export().Texture(t->Native(),filename,ImageFormat::Bmp,nullptr);
    }
}
} // namespace Moho::draw