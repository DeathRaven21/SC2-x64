#pragma once
#include "CommandList.h"

namespace Moho {
enum EUnitCommandQueueStatus : int {};
EUnitCommandType CurrentCommandType(const Unit&);                             // 0x798dd0

class CUnitCommandQueue : public Broadcaster<EUnitCommandQueueStatus> {
public:
    explicit CUnitCommandQueue(Unit* unit=nullptr) : mUnit(unit) {}           // 0x794c10
    CUnitCommand* At(unsigned i) const {                                      // 0x7fa810
        return i<mCommands.size() ? mCommands[i].Get() : nullptr;
    }
    CUnitCommand* Front() const { return At(0); }                              // 0x7fa790
    CUnitCommand* Second() const { return At(1); }                             // 0x7fa7b0
    CUnitCommand* Back() const {                                               // 0x7fa7e0
        return mCommands.empty()?nullptr:mCommands.back().Get();
    }
    int FindId(int id) const {                                                // 0x7fa8f0
        for (unsigned i=0;i<mCommands.size();++i)
            if (auto* c=At(i);c && c->mConstant.mId==id) return int(i);
        return -1;
    }
    void Insert(CUnitCommand&,int index);                                     // 0x7fa830
    void Append(CUnitCommand&);                                               // 0x7fa930
    ~CUnitCommandQueue();
    bool MarksUnit() const;                                                   // 0x7faf50
    void CancelFront();                                                        // 0x7fb210
    void PopFront();                                                           // 0x7faa20
    bool RemoveAt(unsigned index);                                             // 0x7faa90
    bool Remove(CUnitCommand&);                                                // 0x7fab20
    void RotateFront();                                                        // 0x7fabc0
    bool RotateAt(unsigned index);                                             // 0x7fada0
    bool Rotate(CUnitCommand&);                                                // 0x7faf00
    int Remaining(unsigned index) const;                                      // 0x7fb240
    void SetRemaining(unsigned index,int count);                               // 0x7fb270
    unsigned CountFactoryOrders(unsigned& total) const;                        // 0x7fb2d0
    void Retarget(unsigned index,Entity*);                                    // 0x7fb310
    void Clear();                                                              // 0x7fafc0
    bool Dirty() const { return mDirty; }                                      // 0x794d10
    void ResetDirty() { mDirty=false; }                                        // 0x794d20

    Unit* mUnit;
    CUnitCommandList mCommands;
    EUnitCommandType mType=UNITCOMMAND_None,mLastType=UNITCOMMAND_None;
    unsigned mUnknown24=0;
    bool mDirty=true,mUnknown29=false;
private:
    void Changed(int status);
};

void COMMAND_RegisterQueues();
} // namespace Moho
