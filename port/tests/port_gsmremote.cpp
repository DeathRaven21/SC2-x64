#include "../src/moho/GSMLaunchVector.h"
#include "gsmplayer_native.h"
#include "gsmlaunchvectors_fixture.h"

namespace launchvectors {
using Moho::gsm::launch::InsertRemote;
struct Remote {
    std::vector<GSMPlayerData> rows;
    void Insert(Step s) {
        using Pair=decltype(GSMGameData::mPlayers)::value_type;
        auto player=[&] {
            Pair source{static_cast<unsigned char>(s.Seed()),GSMPlayerData{}};
            gsmplayer::Transfer(source.second,s.Seed(),false);
            gsmplayer::Runtime(source.second,false);
            auto copy=source;
            Check(copy.first==static_cast<unsigned char>(s.Seed()));
            copy.second.mUnknown94.clear();
            gsmplayer::Runtime(source.second,true);
            return source.second;
        }();
        gsmplayer::Transfer(player,s.Seed(),true);
        gsmplayer::Runtime(player,true);
        auto it=InsertRemote(rows,s.At(),s.Alias()?rows[s.From()]:player);
        Check(it==rows.begin()+s.At());
        player.mUnknown94.clear();
        gsmplayer::Runtime(*it,true);
        std::printf(" %u.%u",U(rows.capacity()),it->mUnknown10);
    }
    void Read(U n,Step s) {
        auto& p=rows[n];
        gsmplayer::Transfer(p,s.Seed(),true);
        gsmplayer::Runtime(p,true);
        std::printf(" %u",p.mUnknown10);
    }
    static U Bits(float value) {
        U raw;
        std::memcpy(&raw,&value,4);
        return raw;
    }
    static void Limits() {
        // Quiet signaling NaNs on every actual copy, preserving the
        // prefix of an in-place insertion exactly.
        std::vector<GSMPlayerData> players(8);
        players.reserve(11);
        for (U pos:{0,4,10,3}) {
            for (U i=0;i<players.size();++i) {
                U a=0x7f800011u+i,b=0xff800123u+i;
                std::memcpy(&players[i].mUnknown0C,&a,4);
                std::memcpy(&players[i].mUnknown38,&b,4);
            }
            InsertRemote(players,pos,players[5]);
            for (const auto& p:players) std::printf(" %08x.%08x",Bits(p.mUnknown0C),Bits(p.mUnknown38));
            std::puts("");
        }
    }
};
} // namespace launchvectors

int main(int argc,char** argv) { return launchvectors::Run<launchvectors::Remote>(argc,argv); }
