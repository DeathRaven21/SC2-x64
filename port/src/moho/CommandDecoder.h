#pragma once
#include "SimCommand.h"
#include "IssueCommand.h"
#include <memory>

namespace Moho {
class RRuleGameRules;
class Entity;

// A decoder owns its optional replay stream and borrows the destination.
// The destination receives the command synchronously after it is recorded.
class CDecoder final : public IMessageReceiver {
public:
    explicit CDecoder(ICommandSink& sink,std::unique_ptr<gpg::Stream> replay={},
                      RRuleGameRules* rules=nullptr,lua_State* lua=nullptr);   // 0x7ee400
    ~CDecoder();                                                               // 0x7ee440
    void Receive(CMessage&,CMessageDispatcher&) override;                        // 0x7ee490
    // A local match may be captured before its first command is dispatched.
    // The original decoder owns the output for the duration of recording.
    bool BeginRecording(std::unique_ptr<gpg::Stream> output) {
        if (!output || mReplay) return false;
        mReplay=std::move(output);
        return true;
    }
    bool Decode(const CMessage&);                                               // 0x7ee4f0
private:
    ICommandSink& mSink;
    std::unique_ptr<gpg::Stream> mReplay;
    RRuleGameRules* mRules;
    lua_State* mLua;
};

// Adapter for the ICommandSink base of Sim in the original.
class SimulationCommandSink final : public ICommandSink {
public:
    explicit SimulationCommandSink(Sim& sim) : mSim(sim) {}
    void SetCommandSource(unsigned) override;                                 // 0x87b7a0
    void CommandSourceTerminated() override;                                   // 0x87b7f0
    void CheckSync(const SimChecksum&,unsigned beat) override;                 // 0x87b970
    void Pause() override;                                                     // 0x87ba00
    void Resume() override;                                                    // 0x87ba40
    void QuitGame() override;                                                  // 0x87ba60
    void RequestBet() override;                                                // 0x87bb40
    void RespondToBet(bool accept) override;                                   // 0x87bc30
    void SingleStep() override;                                                // 0x87bd20
    void CreateUnit(unsigned army,const RResId&,const SCoordsVec2&,float heading) override; // 0x87be00
    void CreateProp(const char* name,const gpg::Vector3&) override;            // 0x87bf70
    void DestroyEntity(EntId) override;                                        // 0x87bff0
    void WarpEntity(EntId,const VTransform&) override;                         // 0x87c040
    void UnitCommand(EntId,const char* name,const char* value) override;       // 0x87c0c0
    void IssueCommand(const BVIntSet&,const SUnitCommand&,bool clear,bool immediate) override;
    void IssueMobileFactoryCommand(const BVIntSet&,const SUnitCommand&,bool clear) override;
    void IssueFactoryCommand(const BVIntSet&,const SUnitCommand&,bool clear) override;
    void IssueResearchCommand(const SResearchCommand&,bool clear) override;    // 0x87cc40
    void IssueArmyCommand(const SArmyCommand&) override;                       // 0x87ccb0
    void IncreaseCommandCount(int id,int count) override;                       // 0x87cd00
    void DecreaseCommandCount(int id,int count) override;                       // 0x87cd60
    void SetCommandTarget(int id,const SSTITarget& target) override;            // 0x87cdc0
    void SetCommandPosition(int id,const gpg::Vector3& point);                 // 0x87ce80
    void SetCommandType(int id,EUnitCommandType type) override;                 // 0x87cf70
    void SetCommandCells(int id,const gpg::fastvector<SOCellPos>& cells,const gpg::Vector3& point) override; // 0x87cfd0
    void RemoveUnitFromCommand(int id,EntId unit) override;                     // 0x87d0e0
    CommandAdmission mAdmit=nullptr;                                         // optional override of UNIT_CanIssueCommand
    void (*mAdvance)(Sim&,unsigned)=nullptr;
    void Advance(unsigned) override;
    void EjectOthers() override;                                              // 0x87ea00
    void ExecuteLua(const char* name,const LuaObject&) override;               // 0x87d1e0
    void SimCallback(const char* name,const LuaObject&,const BVIntSet&) override; // 0x87d340
    void DoSimCommand(const SimConsoleRequest& request) override {
        SIM_DoSimCommand(mSim,request);
    }
    static bool CanControl(Sim&,Entity&);
private:
    Sim& mSim;
};
} // namespace Moho
