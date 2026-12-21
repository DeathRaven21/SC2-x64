#pragma once
#include "Broadcaster.h"
#include "IdPool.h"
#include "ResearchCommand.h"
#include "ScopedWeakPtr.h"
#include "ScriptObject.h"
#include <map>
#include <vector>

namespace Moho {
class Sim;
class SimArmy;
struct STISnapshotVectors;
enum EResearchCommandEvent : int {};
class CResearchCommand;
using ResearchCommandList=std::vector<ScopedWeakPtr<CResearchCommand>>;

class CResearchCommand : public CScriptObject, public Broadcaster<EResearchCommandEvent> {
public:
    CResearchCommand();                                                        // 0x8b75c0
    CResearchCommand(Sim*,const SResearchCommand&);                            // 0x8b76b0
    ~CResearchCommand() override;                                             // 0x8b7840
    gpg::RType* GetClass() const override;                                     // 0x8b7300
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x8b7320
    static CResearchCommand* FromWeakHead(WeakLink** head) {
        return static_cast<CResearchCommand*>(CScriptObject::FromWeakHead(head));
    }
    static void RegisterReflection();
    static int InstanceCount();                                               // 0x8b8960
    EResearchCommandType Type() const { return mVariable.mType; }              // 0x8b7340
    ResearchCmdId Id() const { return mConstant.mId; }                         // 0x8b7350
    void Attach(SimArmy*,ResearchCommandList&,int index=-1);                  // 0x8b7900
    void Detach(ResearchCommandList&);                                        // 0x8b79c0
    void NotifyListeners() { Notify(EResearchCommandEvent(0)); }               // 0x8b7ac0

    Sim* mSim=nullptr;                                                        // +0x3c
    SSTIResearchCommandConstantData mConstant;                                 // +0x40
    SSTIResearchCommandVariableData mVariable;                                 // +0x4c
    SimArmy* mArmy=nullptr;                                                   // +0x58
    bool mPublished=false,mDirty=true;                                        // +0x5c,+0x5d
};

// The Sim, its Lua VM and the participating armies outlive the database.
// Detached commands are collected at the next snapshot update.
class CResearchCmdDB {
public:
    explicit CResearchCmdDB(Sim* sim) : mSim(sim) {}                          // 0x8bc170
    CResearchCmdDB(const CResearchCmdDB&)=delete;
    CResearchCmdDB& operator=(const CResearchCmdDB&)=delete;
    ~CResearchCmdDB();                                                         // 0x8bc220
    CResearchCommand* Create(SResearchCommand);                                // 0x8bc3e0
    CResearchCommand* Find(ResearchCmdId) const;                               // 0x8bc4b0
    void Remove(ResearchCmdId);                                               // 0x8bc4e0
    void Update(bool force,STISnapshotVectors&);                              // 0x8bc570

    Sim* mSim;
    std::map<unsigned,CResearchCommand*> mCommands;
    IdPool mIds;
    std::vector<ResearchCmdId> mRemoved;
};

void RESEARCH_RegisterList();
} // namespace Moho
