#include "lanprovider_native.h"
#include "GSMGameMessage.h"
#include "Message.h"
#include "lanreply_fixture.h"

namespace lanreply {
using namespace lanprovider;
void Print(const GSMGameData& game) {
    Check((game.mUnknown38>>32)==0);
    Game(unsigned(game.mUnknown38),game.mUnknown44,game.mUnknown14,unsigned(game.mOptions.size()),game.mUnknown48);
}
struct Receiver : Native {
    using Native::Native;
    void Listen() {
        Check(lan.StartFind(this,[this](const GSMGameData& game) {
            std::printf(" found%u",unsigned(lan.Snapshot().size()));
            Print(game);
        },trial.Type()));
    }
    void Feed(const Reply& reply) {
        GSMGameData game;
        game.mUnknown44=reply.GamePort();
        game.mUnknown14=reply.Serial();
        game.mUnknown48=reply.Name();
        game.mOptions.emplace(reply.Option());
        CMessage message(0xf6);
        CMessageStream writer(message);
        for (auto byte:reply.Header()) writer.PutByte(byte);
        Check(WriteGSMGameData(writer,game,1));
        NetDatagram packet;
        packet.resize(message.Size(),0);
        std::memcpy(packet.begin(),message.Data(),message.Size());
        InjectPacket(packet,reply.IP(),reply.Port());
    }
    void Games() {
        auto games=lan.Snapshot();
        std::printf(" count%u",unsigned(games.size()));
        for (const auto& [key,entry]:games) {
            Check(entry.updated>=0);
            std::printf(" key%x.%x",unsigned(key>>32),unsigned(key));
            Print(entry.game);
        }
    }
};
} // namespace lanreply
int main(int argc,char** argv) {
    return lanreply::Run<lanreply::Receiver>(argc,argv);
}
