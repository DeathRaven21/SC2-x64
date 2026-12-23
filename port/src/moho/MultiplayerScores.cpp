#include "MultiplayerSummary.h"
#include "GameSessionManager.h"
#include "SCGameSessionServices.h"
#include "SimVectorCount.h"
#include "UserFrame.h"

namespace Moho {
namespace {
void Append(std::vector<SummaryPlayer*>& column,SummaryPlayer& player) {       // 0xcad930
    if (column.size()==column.capacity())
        column.reserve(SimVectorAppendCapacity<4>(column.size()));
    column.push_back(&player);
}
} // namespace

void MultiplayerSummary::CopyScores(ArmyScoreTable source) {
    // The upper bound is the number of entries. Holes are skipped, existing
    // counters outside that range remain available to later refreshes.
    for (int i=0;i<int(source.size());++i) {
        auto it=source.find(i);
        if (it!=source.end()) scores[i]=it->second;
    }
}

void MultiplayerSummary::Populate() {
    auto* world=host.services?host.services->world:nullptr;
    if (!world) return;
    CopyScores(world->CopyArmyScores());
    players.clear();
    losers.clear();
    winners.clear();
    for (int i=0;i<int(scores.size());++i) {
        auto it=scores.find(i);
        if (it!=scores.end()) byArmy[i].counters=&it->second;
    }
    const auto& roster=world->Player();
    for (auto* army:roster.armies) {
        if (!army) continue;
        auto index=army->mConstant.mIndex;
        GSMPlayerData data;
        if (host.session) host.session->ReadSlot(static_cast<unsigned char>(index),data);
        auto& p=byArmy[int(index)];
        p.team=data.mUnknown24;
        p.slot=data.mUnknown10;
        Append(players,p);
        if (!army->mVariable.mUnknown160) survivor=index;
    }
    localWon=false;
    for (auto* army:roster.armies) {
        if (!army) continue;
        auto& p=byArmy[int(army->mConstant.mIndex)];
        if (army->IsEnemy(survivor)) Append(losers,p);
        else {
            Append(winners,p);
            if (army==roster.Army(world->FocusArmy())) localWon=true;
        }
    }
    if (!host.controller) {
        player.Sort(players);
        player.Sort(losers);
        player.Sort(winners);
        Rating();
    }
    populated=true;
}
} // namespace Moho
