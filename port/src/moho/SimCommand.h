#pragma once
#include "BVIntSet.h"
#include "ArmyCommand.h"
#include "Message.h"
#include "gpg/Geometry.h"

namespace Moho {
class Sim;
class IClientManager;
struct SUnitCommand;
struct SSTITarget;
struct SOCellPos;
struct EntId;
enum EUnitCommandType : int;

// The UI forwards the current selection by entity ID. Resolution takes
// place on the simulation side, after the corresponding beat is received.
struct SimConsoleRequest {
    std::string text;
    gpg::Vector3 position{};
    unsigned army=~0u;
    BVIntSet selection;
};

class ICommandSink {
public:
    virtual void SetCommandSource(unsigned)=0;                                // +0x00
    virtual void CommandSourceTerminated()=0;                                  // +0x04
    virtual void CheckSync(const SimChecksum&,unsigned beat)=0;                // +0x08
    virtual void Pause()=0;                                                    // +0x0c
    virtual void Resume()=0;                                                   // +0x10
    virtual void QuitGame()=0;                                                 // +0x14
    virtual void RequestBet()=0;                                               // +0x18
    virtual void RespondToBet(bool accept)=0;                                  // +0x1c
    virtual void SingleStep()=0;                                               // +0x20
    virtual void CreateUnit(unsigned army,const RResId&,const SCoordsVec2&,float heading)=0; // +0x24
    virtual void CreateProp(const char* name,const gpg::Vector3&)=0;           // +0x28
    virtual void DestroyEntity(EntId)=0;                                       // +0x2c
    virtual void WarpEntity(EntId,const VTransform&)=0;                        // +0x30
    virtual void UnitCommand(EntId,const char* name,const char* value)=0;      // +0x34
    virtual void IssueCommand(const BVIntSet&,const SUnitCommand&,bool clear,bool immediate)=0; // +0x38
    virtual void IssueMobileFactoryCommand(const BVIntSet&,const SUnitCommand&,bool clear)=0;    // +0x3c
    virtual void IssueFactoryCommand(const BVIntSet&,const SUnitCommand&,bool clear)=0;          // +0x40
    virtual void IssueResearchCommand(const SResearchCommand&,bool clear)=0;   // +0x44
    virtual void IssueArmyCommand(const SArmyCommand&)=0;                      // +0x48
    virtual void IncreaseCommandCount(int id,int count)=0;                      // +0x4c
    virtual void DecreaseCommandCount(int id,int count)=0;                      // +0x50
    virtual void SetCommandTarget(int id,const SSTITarget& target)=0;           // +0x54
    virtual void SetCommandType(int id,EUnitCommandType type)=0;                // +0x58
    virtual void SetCommandCells(int id,const gpg::fastvector<SOCellPos>& cells,const gpg::Vector3& point)=0; // +0x5c
    virtual void RemoveUnitFromCommand(int id,EntId unit)=0;                    // +0x60
    virtual void ExecuteLua(const char* name,const LuaObject&)=0;              // +0x64
    virtual void SimCallback(const char* name,const LuaObject&,const BVIntSet&)=0; // +0x68
    virtual void DoSimCommand(const SimConsoleRequest&)=0;                    // +0x6c
    virtual void Advance(unsigned)=0;                                         // +0x70
    virtual void EjectOthers()=0;                                             // +0x74
protected:
    ~ICommandSink()=default;
};

class CMarshaller final : public ICommandSink {
public:
    explicit CMarshaller(IClientManager& clients) : mClients(clients) {}       // 0x7f0970
    void SetCommandSource(unsigned) override;                                 // 0x7f09a0
    void CommandSourceTerminated() override;                                   // 0x7f0a60
    void CheckSync(const SimChecksum&,unsigned beat) override;                 // 0x7f0af0
    void Pause() override;                                                     // 0x7f0c00
    void Resume() override;                                                    // 0x7f0c90
    void QuitGame() override;                                                  // 0x7f0d20
    void RequestBet() override;                                                // 0x7f0db0
    void RespondToBet(bool accept) override;                                   // 0x7f0e40
    void SingleStep() override;                                                // 0x7f0f00
    void CreateUnit(unsigned army,const RResId&,const SCoordsVec2&,float heading) override; // 0x7f0f90
    void CreateProp(const char* name,const gpg::Vector3&) override;            // 0x7f10e0
    void DestroyEntity(EntId) override;                                        // 0x7f11d0
    void WarpEntity(EntId,const VTransform&) override;                         // 0x7f1290
    void UnitCommand(EntId,const char* name,const char* value) override;       // 0x7f1390
    void IssueCommand(const BVIntSet&,const SUnitCommand&,bool clear,bool immediate) override;
    void IssueMobileFactoryCommand(const BVIntSet&,const SUnitCommand&,bool clear) override;
    void IssueFactoryCommand(const BVIntSet&,const SUnitCommand&,bool clear) override;
    void IssueResearchCommand(const SResearchCommand&,bool clear) override;    // 0x7f1780
    void IssueArmyCommand(const SArmyCommand&) override;                       // 0x7f1860
    void IncreaseCommandCount(int id,int count) override;                       // 0x7f1910
    void DecreaseCommandCount(int id,int count) override;                       // 0x7f1a00
    void SetCommandTarget(int id,const SSTITarget& target) override;            // 0x7f1af0
    void SetCommandType(int id,EUnitCommandType type) override;                 // 0x7f1bd0
    void SetCommandCells(int id,const gpg::fastvector<SOCellPos>& cells,const gpg::Vector3& point) override; // 0x7f1cd0
    void RemoveUnitFromCommand(int id,EntId unit) override;                     // 0x7f1df0
    void ExecuteLua(const char* name,const LuaObject&) override;               // 0x7f2020
    void SimCallback(const char* name,const LuaObject&,const BVIntSet&) override; // 0x7f20d0
    void DoSimCommand(const SimConsoleRequest&) override;                     // 0x7f1ef0
    void Advance(unsigned) override;                                          // 0x7f2190
    void StopRecording();                                                     // 0x7f2250
    void EjectOthers() override;                                              // 0x7f22e0
    IClientManager& Clients() const { return mClients; }
private:
    void SendOrder(uint8_t,const BVIntSet&,const SUnitCommand&,bool clear,bool immediate);
    IClientManager& mClients;
};

void SIM_DoSimCommand(Sim&,const SimConsoleRequest&);                         // 0x87d690
} // namespace Moho
