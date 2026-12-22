#include "UISceneImage.h"
#include "UIScene.h"
#include "UISceneTextures.h"
#include "D3DResources.h"
#include "../gpg/FloatMath.h"

namespace Moho::ui {
void SceneImage::Tile(Element& item,unsigned width,unsigned height,const ID3DTextureSheet* cached) const {
    auto* source=cached?cached:sheet.get();
    if (tiled && source) {
        auto size=source->GetSize();
        item.style.uv={0,0,float(static_cast<long double>(width)/size.x),
                           float(static_cast<long double>(height)/size.y)};      // 0xb17870
    }
}

void SceneImage::SetTexture(Element& item,ID3DDeviceResources* device,const char* name,
                            SceneTextures* queue,unsigned width,unsigned height) {
    auto& path=item.style.textures[0];
    if (!name || !*name) {
        path.clear();
        sheet.reset();
        return;
    }
    // Queueing keeps the currently displayed sheet. Finalization calls
    // Refresh using the name now held by the control.
    if (queue && queue->collecting) queue->Queue(name,item);
    else {
        if (path==name && sheet) return;
        sheet=device?device->LoadTexture(name,nullptr,false):nullptr;
        if (sheet) sheet->GetTexture();
        Tile(item,width,height);
    }
    if (name!=path.c_str()) path=name;
}

void SceneImage::Refresh(Element& item,ID3DDeviceResources* device,SceneTextures* queue,
                         unsigned width,unsigned height) {
    SetTexture(item,device,item.style.textures[0].c_str(),queue,width,height);
}

void SceneImage::SetPixels(Element& item,ID3DDeviceResources& device,unsigned width,unsigned height,
                           const std::uint8_t* rgba,std::size_t size) {
    std::uint64_t count=std::uint64_t(width)*height;
    if (count>UINT32_MAX/4 || count>size/4 || (!rgba && count)) return;
    sheet=device.CreateTexture(width,height,2);
    item.style.textures[0]="dynamic";
    if (!sheet) return;
    unsigned pitch=0;
    void* pixels=nullptr;
    if (!sheet->Lock(pitch,pixels)) return;
    // The original writes a single packed BGRA run even for a padded pitch.
    auto* out=static_cast<std::uint8_t*>(pixels);
    if (out) for (std::size_t i=0;i<count*4;i+=4) {
        out[i]=rgba[i+2];
        out[i+1]=rgba[i+1];
        out[i+2]=rgba[i];
        out[i+3]=rgba[i+3];
    }
    sheet->Unlock();
}

void SceneImage::Update(Element& item,float elapsed) const {
    if (scroll.x==0 && scroll.y==0) return;
    float u=scroll.x*elapsed,v=scroll.y*elapsed;
    auto& r=item.style.uv;
    r.x0+=u;
    r.x1+=u;
    r.y0+=v;
    r.y1+=v;
}

void SceneImage::SetUVPivot(draw::Point2 value) {
    hasUVPivot=true;
    uvPivot={gpg::LoadX87(value.x),gpg::LoadX87(value.y)};
}
} // namespace Moho::ui