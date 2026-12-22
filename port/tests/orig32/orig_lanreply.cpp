#include "session_storage.h"
#include "lan_provider.h"
#include "../lanreply_fixture.h"

namespace lanreply {
using namespace lanprovider;
void GameAt(U game) {
    Check(!Word(game+0x3c));
    Game(Word(game+0x38),Word(game+0x44)&65535,Word(game+0x14),Word(game+0xcc),
         sti32::strings::Text(game+0x48));
}
void __cdecl Found(U game) {
    std::printf(" found%u",Word(self+0x30));
    GameAt(game);
}
struct Receiver : Original {
    using Original::Original;
    void Listen() {
        Check(Call(0xaf6920,{0,self,0,0,self},{P(reinterpret_cast<void*>(Found)),sample.Type()})&255);
    }
    void Feed(const Reply& reply) {
        gsmgame::Record game;
        Word(P(&game)+0x30)=3;
        Word(P(&game)+0x44)=reply.GamePort();
        Word(P(&game)+0x14)=reply.Serial();
        auto name=reply.Name();
        Call(0x405770,{0,P(&game)+0x48},{P(name.data()),U(name.size())});
        gsmgame::Option(P(&game),reply.Option());
        gsmplayer::Message message(0xf6);
        gsmplayer::MessageStream writer(message,false);
        for (auto byte:reply.Header()) Call(0xb83460,{0,P(&writer)},{byte});
        Call(0xaecd50,{P(&game)},{gsmadapter32::link,P(&writer)});
        Call(0xaf77f0,{0,self},{P(&message),P(&socketObject),reply.IP(),reply.Port()});
    }
    void Games() {
        U head=Word(self+0x2c);
        std::printf(" count%u",Word(self+0x30));
        for (U it=Word(head);it!=head;Call(0xaf8a10,{0,0,P(&it)})) {
            std::printf(" key%x.%x",Word(it+20),Word(it+16));
            GameAt(it+0x20);
        }
    }
};
} // namespace lanreply
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    storage32::Release(0xaf82f0,0xaf8384,0xaf8388,0xbbc8a0);
    storage32::Blocks(0xaf8b60,480,1,{0xaf8318,0xaf87a5});
    lanprovider::Prepare();
    return lanreply::Run<lanreply::Receiver>(argc,argv);
}
