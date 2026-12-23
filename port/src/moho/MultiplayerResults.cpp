#include "MultiplayerSummary.h"
#include "GameSort.h"
#include "../gpg/FloatMath.h"

namespace Moho {
SummaryPlayer::SummaryPlayer(const SummaryPlayer& p)
    :slot(p.slot),name(p.name),field20(p.field20),factionIndex(p.factionIndex),faction(p.faction),flag(p.flag),
     colorIndex(p.colorIndex),score(gpg::LoadX87(p.score)),team(p.team),counters(p.counters),detail(p.detail) {}

bool SummaryPlayer::operator()(const SummaryPlayer* a,const SummaryPlayer* b) const {
    return a->score>b->score;
}

void SummaryPlayer::Sort(std::vector<SummaryPlayer*>& order) const {
    GameSort(order.begin(),order.end(),int(order.size()),*this);
}
} // namespace Moho
