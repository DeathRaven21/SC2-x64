#pragma once
#include "ResearchDB.h"

namespace Moho {
enum EResearchQueueStatus : int {};

class CResearchQueue : public Broadcaster<EResearchQueueStatus> {
public:
    explicit CResearchQueue(SimArmy* army=nullptr) : mArmy(army) {}            // 0x80b010
    ~CResearchQueue();                                                        // 0x80b080
    const ResearchCommandList& Commands() const { return mCommands; }         // 0x8bfeb0
    CResearchCommand* Front() const { return At(0); }                         // 0x8bfec0
    CResearchCommand* Second() const { return At(1); }                        // 0x8bfee0
    CResearchCommand* Back() const {                                          // 0x8bff10
        return mCommands.empty() ? nullptr:mCommands.back().Get();
    }
    CResearchCommand* At(unsigned i) const {                                 // 0x8bff40
        return i<mCommands.size() ? mCommands[i].Get():nullptr;
    }
    void Insert(CResearchCommand&,int index);                                // 0x8bff60
    int FindId(ResearchCmdId) const;                                         // 0x8bffd0
    void Append(CResearchCommand&);                                          // 0x8c0010
    void PopFront();                                                         // 0x8c0030
    bool RemoveAt(unsigned index);                                           // 0x8c0080
    bool Remove(CResearchCommand&);                                          // 0x8c00e0
    void RotateFront();                                                      // 0x8c0130
    bool RotateAt(unsigned index);                                           // 0x8c0210
    bool Rotate(CResearchCommand&);                                          // 0x8c0380
    void Clear();                                                            // 0x8c03d0
    void CancelFront();                                                      // 0x8c04c0

    SimArmy* mArmy;                                                          // +0x08
    ResearchCommandList mCommands;                                           // +0x0c
    EResearchCommandType mType=RESEARCHCOMMAND_None;                          // +0x1c
    unsigned mUnknown20=0;
    bool mDirty=true;                                                        // +0x24
private:
    void Changed(int status);
};

void RESEARCH_IssueCommand(Sim&,const SResearchCommand&,bool clear);           // 0x8c0860
} // namespace Moho
