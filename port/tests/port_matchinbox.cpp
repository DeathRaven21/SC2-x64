#include "matchinbox_fixture.h"
#include "gsmgame_native.h"
#include "../src/moho/MatchmakingInbox.h"
#include "../src/moho/SimVectorCount.h"

namespace matchinbox {
using namespace Moho;
U Raw(float x) { U bits;std::memcpy(&bits,&x,4);return bits; }
void Load(float& x,U bits) { std::memcpy(&x,&bits,4); }
struct Native {
    MatchmakingInbox box;
    void Dismiss() {
        box.Dismiss([&](bool show) {
            Check(!show && box.pending);
            std::printf(" dismiss");
        });
        Check(!box.pending);
    }
    void Publish(Case t) {
        GSMGameData game;
        gsmgame::Fill(game,t.i);
        gsmgame::Runtime(game,false);
        MatchmakingResult::Players values(t.Size());
        for (U j=0;j<t.Size();++j) {
            auto& value=values[j];
            gsmplayer::Transfer(value,t.Player(j),false);
            gsmplayer::Runtime(value,false);
            if (t.Special()) {
                Load(value.mUnknown0C,0x7f800001u+j);
                Load(value.mUnknown38,0xff800123u+j);
            }
        }
        box.Publish(game,t.Value(),values);
        game.mPlayers.clear();
        game.mOptions.clear();
        values.clear();
        auto& result=box.result;
        gsmgame::Verify(result.game,t.i);
        gsmgame::Runtime(result.game,true);
        auto& players=result.players;
        Check(players.size()==t.Size() && box.pending);
        result.AssignPlayers(players);
        Log(box.pending,result.value,U(players.size()),U(players.capacity()));
        for (U j=0;j<t.Size();++j) {
            auto& value=players[j];
            if (!t.Special()) gsmplayer::Transfer(value,t.Player(j),true);
            gsmplayer::Runtime(value,true);
            Row(Raw(value.mUnknown0C),Raw(value.mUnknown38));
        }
        auto at=players.erase(players.begin()+t.First(),players.begin()+t.Last());
        std::printf(" erase%u",U(at-players.begin()));
        for (auto& value:players) std::printf(" %08x",value.mUnknown10);
    }
};
} // namespace matchinbox

int main(int argc,char** argv) {
    int result=matchinbox::Run<matchinbox::Native>(argc,argv);
    try {
        Moho::SimVectorCount<matchinbox::stride>(0xffffffffu/matchinbox::stride+1);
        matchinbox::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}