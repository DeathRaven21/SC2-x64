#include "MatchmakingInbox.h"
#include "GSMDataCopy.h"
#include "SimVectorCount.h"

namespace Moho {
void MatchmakingResult::AssignPlayers(const Players& source) {
    if (&players==&source) return;
    if (source.size()>players.capacity()) {
        // 0xade170 reserves exactly the replacement count after dropping
        // old storage. The limit uses the original 0xa4-byte record.
        Players{}.swap(players);
        players.reserve(SimVectorCount<0xa4>(source.size()));
    }
    players.assign(source.begin(),source.end());
    for (auto& player:players) gsm::RoundPlayer(player);
}

void MatchmakingInbox::Publish(const GSMGameData& game,unsigned value,MatchmakingResult::Players players) {
    std::lock_guard lock(mutex);
    result.AssignPlayers(players);
    gsm::AssignGame(result.game,game);
    result.value=value;
    pending=true;
}

void MatchmakingInbox::Dismiss(const std::function<void(bool)>& setDialogVisible) {
    if (!pending) return;
    // The callback runs before locking and can still observe the old flag.
    if (setDialogVisible) setDialogVisible(false);
    std::lock_guard lock(mutex);
    pending=false;
}
} // namespace Moho