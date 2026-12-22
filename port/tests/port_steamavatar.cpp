#include "SteamAvatar.h"
#include "FrontendPlayer.h"
#include "steamavatar_fixture.h"

namespace steamavatar {
struct Native {
    void Load() {
        Moho::FrontendPlayer player;
        player.platform=t.Active();
        Moho::SteamAvatarSource source{Avatar,Size,Fill};
        U w=3,h=5;
        auto buffer=gpg::CopyMemBuffer("abc",3);
        auto saved=buffer;
        bool ok=source.Load(player,t.User(),buffer,w,h);
        Result(ok,w,h,buffer.mBegin,U(buffer.Size()));
        Check(!std::memcmp(saved.mBegin,"abc",3));
    }
};
static void Missing() {
    Moho::FrontendPlayer player;
    player.platform=true;
    auto buffer=gpg::CopyMemBuffer("xyz",3);
    U w=1,h=1;
    Moho::SteamAvatarSource source;
    Check(!source.Load(player,0,buffer,w,h));
    source.avatar=[](Id,int){return 4;};
    source.dimensions=[](int,U& w,U& h){w=0x80000000u;h=8;return true;};
    source.rgba=[](int,char*,int){std::abort();return false;};
    Check(!source.Load(player,0,buffer,w,h) && buffer.Size()==3);
}
} // namespace steamavatar
int main(int argc,char** argv) {
    steamavatar::Missing();
    return steamavatar::Run<steamavatar::Native>(argc,argv);
}
