#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "GSMDataCopy.h"
#include "gpg/Str.h"
#include <algorithm>

namespace {
unsigned SlotBit(unsigned char slot) { return 1u<<(slot&31); }

// The original tests the shifted bit against the Boolean result of
// comparing the entire mask to zero. This matters for every slot above 0.
bool SlotBlocked(unsigned mask,unsigned char slot) {
    return (SlotBit(slot)&unsigned(mask==0))!=0;
}
} // namespace

bool GameSessionManager::ReadSlot(unsigned char slot,GSMPlayerData& result) const {
    std::lock_guard lock(mMutex);
    auto* player=FindSlot(slot);
    if (!player) return false;
    result=*player;
    Moho::gsm::RoundPlayer(result);
    return true;
}

bool GameSessionManager::SetSlotBit(unsigned char slot) {
    std::unique_lock lock(mMutex);
    if (!mActive) return false;
    auto bit=SlotBit(slot);
    if (mGame.mUnknown28&bit) return true;
    mGame.mUnknown28|=bit;
    lock.unlock();
    Publish();
    return true;
}

bool GameSessionManager::UpdateSlotMask(unsigned char slot,unsigned& reason) {
    std::unique_lock lock(mMutex);
    if (!mActive) return false;
    if (SlotBlocked(mGame.mUnknown28,slot)) return true;
    if (FindSlot(slot)) {
        reason=4;
        return false;
    }
    mGame.mUnknown28|=~SlotBit(slot);                                          // 0xad622e
    lock.unlock();
    Publish();
    return true;
}

bool GameSessionManager::InsertPlayer(GSMPlayerData& player,unsigned& reason) {
    std::unique_lock lock(mMutex);
    if (!mActive) return false;
    if (SlotBlocked(mGame.mUnknown28,player.mUnknown28)) {
        reason=8;
        return false;
    }
    if (FindSlot(player.mUnknown28)) {
        reason=4;
        return false;
    }
    player.mUnknown35=FirstOpenStart();
    if (player.mUnknown35==mGame.mUnknown80) {
        reason|=0x200;
        return false;
    }
    auto it=mGame.mPlayers.emplace(player.mUnknown28,player);
    Moho::gsm::RoundPlayer(it->second);
    if (player.mUnknown2A) ++mGame.mUnknown25;
    lock.unlock();
    Publish();
    return true;
}

bool GameSessionManager::RemovePlayer(const GSMPlayerData& player,unsigned& reason) {
    std::unique_lock lock(mMutex);
    if (!mActive) return false;
    const auto* entry=FindPlayer(player);
    if (!entry) {
        reason=0x40;
        lock.unlock();
        Publish();
        return true;
    }
    auto copy=*entry;
    Moho::gsm::RoundPlayer(copy);
    if (copy.mUnknown10==LocalPlayer().mUnknown10) {
        reason|=0x10;
        return false;
    }
    auto transport=mTransport;
    lock.unlock();
    if (transport && transport->remove) transport->remove(copy,2);
    else if (transport && transport->connection) transport->connection->Remove(copy,2);
    lock.lock();
    // The transport may have updated the roster during the call.
    auto range=mGame.mPlayers.equal_range(copy.mUnknown28);
    auto pos=std::find_if(range.first,range.second,[&](const auto& pair) {
        return pair.second.mUnknown10==copy.mUnknown10;
    });
    if (pos!=range.second) {
        mGame.mPlayers.erase(pos);
        if (copy.mUnknown2A) --mGame.mUnknown25;
    }
    lock.unlock();
    Publish();
    return true;
}

bool GameSessionManager::TrimPlayers() {
    std::lock_guard lock(mMutex);
    if (!mActive) return false;
    while (mGame.mPlayers.size()>1) {
        auto pos=mGame.mPlayers.upper_bound(static_cast<unsigned char>(mGame.mUnknown40));
        if (pos==mGame.mPlayers.end()) break;
        unsigned reason=0x400;
        // Stop if a malformed roster cannot remove the selected record.
        auto before=mGame.mPlayers.size();
        if (!RemovePlayer(pos->second,reason) || mGame.mPlayers.size()>=before) break;
    }
    return true;
}

bool GameSessionManager::RequestTrim() {
    std::unique_lock lock(mMutex);
    if (mActive) return TrimPlayers();
    auto transport=mTransport;
    lock.unlock();
    if (transport && transport->trimPlayers) transport->trimPlayers(LocalPlayer());
    else if (transport && transport->connection) transport->connection->SendTrim(LocalPlayer());
    return true;
}

void GameSessionManager::FillAIPlayers() {
    std::unique_lock lock(mMutex);
    const auto size=mGame.mPlayers.size();
    if (size>=mGame.mUnknown80) return;
    const auto needed=mGame.mUnknown80-size;
    for (unsigned i=1;i<=needed;++i) {
        GSMPlayerData ai;
        ai.mUnknown40=gpg::STR_Printf("AI_%d",int(i));
        ai.mUnknown28=static_cast<unsigned char>(mGame.mPlayers.size());
        ai.mUnknown10=ai.mUnknown28+99;
        ai.mUnknown2A=false;
        ai.mUnknown24=DefaultAITeam();
        mGame.mPlayers.emplace(ai.mUnknown28,ai);
        Event added(Event::PlayerAdded);
        added.player=&ai;
        for (auto& listener:Listeners(added.kind)) {
            lock.unlock();
            (*listener)(added);
            lock.lock();
        }
    }
}
