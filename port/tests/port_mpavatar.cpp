#include "mpavatar_fixture.h"
#include "../src/moho/MultiplayerAvatar.h"
#include "../src/moho/UIScene.h"
#include "../src/moho/D3DResources.h"
#include "../src/moho/GSMPlayerData.h"

namespace mpavatar {
using namespace Moho;
struct Sheet : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
    bool Lock(U& pitch,void*& data) override { return mpavatar::Lock(pitch,data); }
    bool Unlock() override { return mpavatar::Unlock(); }
};
struct Native : ID3DDeviceResources {
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher* watcher,bool fallback) override {
        Verify(!watcher && !fallback);
        return {};
    }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U width,U height,U format,bool dynamic) override {
        Verify(!dynamic);
        Create(width,height,format);
        return std::make_shared<Sheet>();
    }
    void Apply() {
        FrontendPlayer local;
        local.platform=Active();
        SteamAvatarSource source{Avatar,Size,Fill};
        GSMPlayerData player;
        player.mId=static_cast<std::int64_t>(User());
        player.mUnknown29=static_cast<unsigned char>(Faction());
        player.mUnknown2A=Custom();
        ui::Element item;
        item.kind=ui::Kind::Image;
        item.visible=Visible();
        item.style.textures[0]="prior";
        MultiplayerAvatar{&local,&source,this}.Apply(Provided()?&item:nullptr,player);
        Result(item.visible,item.style.textures[0].c_str());
    }
};
} // namespace mpavatar
int main(int argc,char** argv) { return mpavatar::Run<mpavatar::Native>(argc,argv); }
