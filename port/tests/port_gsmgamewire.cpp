#include "GSMGameMessage.h"
#include "Message.h"
#include "gsmgamewire_fixture.h"
#include "gsmplayer_native.h"

namespace gsmgamewire {
using namespace Moho;
void Trial(U i) {
    anires::sequence=i;
    GSMGameData game;
    Settings(i,[&](U,auto value,auto member) { member(game)=value; });
    for (auto [key,j]:gsmgame::Entries(i)) {
        auto& p=game.mPlayers.emplace(key,GSMPlayerData{})->second;
        gsmplayer::Transfer(p,j,false);
        p.mUnknown08=bool(j&1);
        p.mUnknown3C=bool(j&2);
        p.mUnknown28=Slot(j);
        p.mUnknown40=gsmplayer::PacketString(j,0x40);
        p.mDifficulty=gsmplayer::PacketString(j,0x78);
        p.mUnknown94=gsmplayer::Metadata(j);
    }
    game.mOptions=Options(i);
    CMessage message(0x4f);
    CMessageStream output(message);
    Check(WriteGSMGameData(output,game,i%5));
    output.PutByte(0x78);
    Dump(message.Data(),message.Size());
    CMessageStream input(static_cast<const CMessage&>(message));
    GSMGameData copy;
    Check(ReadGSMGameData(input,copy,i%5));
    Check(input.GetByte()==0x78 && input.AtEnd());
    Keys(U(copy.mPlayers.size()),copy.mUnknown38);
    for (auto& entry:copy.mPlayers) {
        Check(entry.first==entry.second.mUnknown28);
        std::printf(" %u",U(entry.first));
    }
    std::puts("");
    CMessage mirror(0x4f);
    CMessageStream back(mirror);
    Check(WriteGSMGameData(back,copy,i%5));
    Dump(mirror.Data(),mirror.Size());

    // A short final field cannot publish a partly decoded game.
    mirror.Resize(mirror.PayloadSize()-1);
    CMessageStream truncated(static_cast<const CMessage&>(mirror));
    const auto id=copy.mId;
    Check(!ReadGSMGameData(truncated,copy,i%5) && copy.mId==id);
}
} // namespace gsmgamewire
int main(int argc,char** argv) {
    unsigned n=argc>1 ? std::atoi(argv[1]):512;
    for (unsigned i=0;i<n;++i) gsmgamewire::Trial(i);
}
