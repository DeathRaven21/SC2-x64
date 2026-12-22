#include "VoiceTables.h"
#include "voicetables_fixture.h"
#include <iterator>

namespace voicetables {
using namespace Moho;
struct Native {
    detail::VoicePlayers players;
    detail::VoiceBuffers buffers;
    U Size() const { return U(players.size()); }
    void Insert(U uid,U seed,U hint) {
        auto id=static_cast<long long>((std::uint64_t(~seed)<<32)|seed);
        PlayerVoiceConfig value{id,uid,nullptr,bool(seed&1),bool(seed&2),bool(seed&4),bool(seed&8)};
        auto [it,inserted]=detail::AddVoicePlayer(players,value);
        Check(it==players.find(uid));
        Print(U(inserted));
        if (hint) {
            auto pos=hint==1?buffers.begin():hint==2?buffers.end():std::next(buffers.begin(),buffers.size()/2);
            auto slot=buffers.try_emplace(pos,uid);
            Check(slot==buffers.find(uid));
        }
        auto& slot=detail::VoiceBufferSlot(buffers,uid);
        Check(!slot && &slot==&buffers.find(uid)->second);
    }
    void Trace() const {
        Check(players.size()==buffers.size());
        Print(Size());
        auto channel=buffers.begin();
        for (auto& [key,p]:players) {
            Check(key==channel++->first && key==p.uid && !p.connection);
            Print(key);Print(U(p.id));Print(U(std::uint64_t(p.id)>>32));
            Print(U(p.active)+256u*p.hasVoice+65536u*p.muted+16777216u*p.remoteMuted);
        }
    }
    void Erase(U first,U last) {
        auto remove=[&](auto& table) {
            auto after=std::next(table.begin(),last);
            Check(table.erase(std::next(table.begin(),first),after)==after);
        };
        remove(players);remove(buffers);
    }
    static void Limits() {
        for (U n:{0xaaaaaa9u,0x1ffffffeu}) {
            detail::CheckVoiceSize(n-1,n);
            try { detail::CheckVoiceSize(n,n);std::abort(); }
            catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"map/set<T> too long")); }
        }
    }
};
} // namespace voicetables
int main(int argc,char** argv) { return voicetables::Run<voicetables::Native>(argc,argv); }
