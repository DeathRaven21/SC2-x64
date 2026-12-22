#pragma once
#include "Camera.h"
#include "SimCommand.h"
#include "gpg/TimedMutex.h"
#include "gpg/Time.h"
#include <functional>

namespace Moho {
struct MohoAppHost;
class ISTIDriver {
public:
    virtual unsigned DoSimCommand(const SimConsoleRequest&)=0;                  // +0xa4
protected:
    ~ISTIDriver()=default;
};

class CSimDriver final : public ISTIDriver {
public:
    using Clock=int64_t(*)();
    explicit CSimDriver(ICommandSink& sink,Clock clock=gpg::time::GetTicks)
        : mSink(sink),mClock(clock) {}
    IClientManager& Clients() const;                                           // 0x868f40
    void EjectOthers();                                                        // 0x869930
    void PollWhileWaiting(MohoAppHost&);                                       // 0x86e130
    void Slot10() const {}                                                    // 0x869c10
    float Slot2C() const { return 0.f; }                                      // 0x86a650
    void SetFocusArmy(int index);                                            // 0x868f60
    void SetCameras(const std::vector<draw::Camera>&);                        // 0x869070
    void SetInputFlag(bool);                                                   // 0x869000
    void SetSelection(const BVIntSet& ids);                                   // 0x869210
    unsigned Pause();                                                           // 0x86a690
    unsigned Resume();                                                          // 0x86a760
    unsigned QuitGame();                                                        // 0x86a830
    unsigned StopRecording();                                                   // 0x86a900
    unsigned RequestBet();                                                      // 0x86a9d0
    unsigned RespondToBet(bool accept);                                         // 0x86aaa0
    unsigned SingleStep();                                                      // 0x86ab70
    unsigned CreateUnit(unsigned army,const RResId& unit,const SCoordsVec2& position,float heading);// 0x86ac40
    unsigned CreateProp(const char* name,const gpg::Vector3& position);         // 0x86ad20
    unsigned DestroyEntity(EntId id);                                           // 0x86adf0
    unsigned WarpEntity(EntId id,const VTransform& pose);                       // 0x86aec0
    unsigned UnitCommand(EntId id,const char* name,const char* value);          // 0x86af90
    unsigned IssueCommand(const BVIntSet& ids,const SUnitCommand& order,bool clear,bool immediate);// 0x86b070
    unsigned IssueMobileFactoryCommand(const BVIntSet& ids,const SUnitCommand& order,bool clear);// 0x86b150
    unsigned IssueFactoryCommand(const BVIntSet& ids,const SUnitCommand& order,bool clear);// 0x86b230
    unsigned IssueResearchCommand(const SResearchCommand& command,bool clear);  // 0x86b310
    unsigned IssueArmyCommand(const SArmyCommand& command);                     // 0x86b3e0
    unsigned IncreaseCommandCount(int id,int count);                            // 0x86b4b0
    unsigned DecreaseCommandCount(int id,int count);                            // 0x86b580
    unsigned SetCommandTarget(int id,const SSTITarget& target);                 // 0x86b650
    unsigned SetCommandType(int id,EUnitCommandType type);                      // 0x86b720
    unsigned SetCommandCells(int id,const gpg::fastvector<SOCellPos>& cells,const gpg::Vector3& point);// 0x86b7f0
    unsigned RemoveUnitFromCommand(int id,EntId unit);                          // 0x86b8d0
    unsigned ExecuteLua(const char* name,const LuaObject& data);                // 0x86b9a0
    unsigned SimCallback(const char* name,const LuaObject& data,const BVIntSet& ids);// 0x86ba70
    unsigned DoSimCommand(const SimConsoleRequest&) override;                   // 0x86bb50

    unsigned mBeat=0;                                                          // +0x24
    int mFocusArmy=-1;                                                        // +0xc8
    ICommandSink& mSink;                                                       // +0x28
    gpg::TimedMutex mCommandLock;                                              // +0x30
    int64_t mEpoch=0;                                                          // +0x40
    std::function<void()> mSignal;                                             // +0x48
    int64_t mPendingSince=0;                                                   // +0x60
private:
    void WakePending();
    template<class Fn> unsigned Submit(Fn send);
    Clock mClock;
public:
    BVIntSet mSelection;                                                       // +0xe8
    std::vector<draw::Camera> mCameras;                                        // +0xcc
    bool mInputFlag=false;                                                     // +0xdc
};
} // namespace Moho
