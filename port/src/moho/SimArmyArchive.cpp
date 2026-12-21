#include "SimArmyArchive.h"
#include "ArmyImpl.h"
#include "Sim.h"
#include "gpg/Archive.h"
#include <stdexcept>

namespace Moho {
using namespace gpg;
void WriteSimArmies(WriteArchive& a,const Sim& sim) {
    a.WriteUInt(unsigned(sim.mArmies.size()));
    for (auto* army:sim.mArmies) {
        RRef owner{};
        a.WritePointer(REF_MakeDynamic(army),kTrackOwned,&owner);
    }
}

void ReadSimArmies(ReadArchive& a,Sim& sim,std::vector<std::unique_ptr<CArmyImpl>>& owned) {
    unsigned count;
    a.ReadUInt(&count);
    sim.mArmies.resize(count);
    for (auto*& army:sim.mArmies) {                                            // 0x885b50
        RRef owner{};
        auto* info=a.ReadPointer(&owner);
        if (!info->mObj) {
            army=nullptr;
            continue;
        }
        auto ref=REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<SimArmy>());
        auto* next=static_cast<SimArmy*>(ref.mObj);
        if (!next) throw std::runtime_error("invalid army reference");
        if (info->mState==kTrackUnowned) {
            auto* instance=dynamic_cast<CArmyImpl*>(next);
            if (!instance) throw std::runtime_error("unknown simulation army type");
            owned.emplace_back(instance);
            info->mState=kTrackOwned;
        } else if (info->mState!=kTrackOwned)
            throw std::runtime_error("unexpected shared army reference");
        army=next;
    }
}
} // namespace Moho
