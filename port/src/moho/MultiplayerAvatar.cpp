#include "MultiplayerAvatar.h"
#include "D3DResources.h"
#include "GSMPlayerData.h"
#include "UIScene.h"

namespace Moho {
void MultiplayerAvatar::Apply(ui::Element* item,const GSMPlayerData& data) const {
    if (!item) return;
    auto& image=item->style.image;
    if (!data.mUnknown2A) {
        constexpr const char* portraits[]{
            "/textures/ui/common/pc/frontend/temp_avatars/uefavatar.dds",
            "/textures/ui/common/pc/frontend/temp_avatars/cybranavatar.dds",
            "/textures/ui/common/pc/frontend/temp_avatars/illuminateavatar.dds"
        };
        if (data.mUnknown29<std::size(portraits))
            image.SetTexture(*item,device,portraits[data.mUnknown29],textures);
        else if (data.mUnknown29==255) item->SetVisible(false);
        return;
    }
    gpg::MemBuffer<char> pixels;
    unsigned width=0,height=0;
    if (player && source && source->Load(*player,data.mId,pixels,width,height)) {
        if (device) image.SetPixels(*item,*device,width,height,
                                    reinterpret_cast<const std::uint8_t*>(pixels.mBegin),pixels.Size());
    } else image.SetTexture(*item,device,"/textures/ui/common/pc/frontend/temp_avatar.dds",textures);
}
} // namespace Moho
