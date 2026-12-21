#pragma once
#include "ResearchQueue.h"
#include "Task.h"
#include <memory>

namespace Moho {
struct ResearchDef;
enum EResearchResult : int {};

class CResearchTask : public CTask {
public:
    CResearchTask();                                                          // 0x8bea40
    CResearchTask(SimArmy*,Sim*);                                             // 0x8be9b0
    explicit CResearchTask(CResearchTask& parent);                             // 0x8c1930
    CResearchTask(const CResearchTask&)=delete;
    CResearchTask& operator=(const CResearchTask&)=delete;
    ~CResearchTask() override;                                               // 0x8c39c0
    static int InstanceCount();

    SimArmy* mArmy=nullptr;                                                   // +0x1c
    Sim* mSim=nullptr;
    int mState=0;
    EResearchResult* mResultOut=nullptr;
    EResearchResult mResult{};
};

class IResearchDispatch {
public:
    virtual ~IResearchDispatch()=default;                                      // 0x8be990
};

class IResearchDispatchImpl final : public CResearchTask,public IResearchDispatch,
                                    public Listener<EResearchQueueStatus> {
public:
    IResearchDispatchImpl()=default;                                           // 0x8bee80
    explicit IResearchDispatchImpl(SimArmy&);                                  // 0x8bec20
    ~IResearchDispatchImpl() override;                                        // 0x8becf0
    int Execute() override;                                                   // 0x8beda0
    void OnEvent(EResearchQueueStatus) override;                              // 0x8bee10
    void Start();

    bool mPopNext=false;                                                      // +0x40
    CResearchQueue* mQueue=nullptr;                                           // +0x44
};

class CResearchScriptTask final : public CResearchTask,public CScriptObject,
                                   public Listener<EResearchCommandEvent> {
public:
    CResearchScriptTask()=default;                                            // 0x8c1a40
    CResearchScriptTask(CResearchTask& parent,CResearchCommand*);              // 0x8c1af0
    ~CResearchScriptTask() override;                                          // 0x8c2950
    gpg::RType* GetClass() const override;                                    // 0x8c1a00
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x8c1a20
    int Execute() override;                                                   // 0x8c26f0
    void OnEvent(EResearchCommandEvent) override;                             // 0x8c2900
    static LuaObject Metatable(lua_State*);                                  // 0x8c2c00
    ResearchDef* Definition();                                                // 0x8c2a60

    CResearchCommand* mCommand=nullptr;                                        // +0x70
    std::string mName;
    LuaObject mData;                                                          // +0x90
    int mDuration=0;                                                          // +0xa4
    ResearchDef* mDefinition=nullptr;
    unsigned mTech=0;
};

// The simulation owns the stage and the thread. The caller owns the
// dispatch. Its army, simulation, command database and Lua VM must outlive it.
std::unique_ptr<IResearchDispatch> MakeResearchDispatch(SimArmy&);             // 0x8bf240
void RESEARCH_RegisterTasks();

// The CArmyImpl research members. Destroy before the army and its simulation.
// Clearing the live queue interrupts the running child before deleting it.
class ArmyResearchState {
public:
    explicit ArmyResearchState(SimArmy&);
    ~ArmyResearchState();
    ArmyResearchState(const ArmyResearchState&)=delete;
    ArmyResearchState& operator=(const ArmyResearchState&)=delete;
private:
    SimArmy& mOwner;
    std::unique_ptr<CResearchQueue> mQueue;
    std::unique_ptr<IResearchDispatch> mDispatch;
};
} // namespace Moho
