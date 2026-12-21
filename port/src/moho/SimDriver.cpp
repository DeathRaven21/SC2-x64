#include "SimDriver.h"

namespace Moho {
// Selection is shared UI state. It does not enqueue a gameplay message
// or wake the simulation worker.
void CSimDriver::SetSelection(const BVIntSet& ids) {
    std::lock_guard<gpg::TimedMutex> guard(mCommandLock);
    if (!mSelection.Equals(ids)) mSelection=ids;
}

void CSimDriver::WakePending() {
    if (mPendingSince) return;
    mPendingSince=int64_t(uint64_t(mClock())-uint64_t(mEpoch));
    if (mSignal) mSignal();
}

void CSimDriver::SetFocusArmy(int index) {
    std::lock_guard<gpg::TimedMutex> guard(mCommandLock);
    if (index==mFocusArmy) return;
    mFocusArmy=index;
    WakePending();
}

// All gameplay submissions publish the first pending timestamp and wake
// the worker under the same lock as the serialized command. Callers use
// the returned beat to reconcile predicted commands with snapshots.
template<class Fn>
unsigned CSimDriver::Submit(Fn send) {
    std::lock_guard<gpg::TimedMutex> guard(mCommandLock);
    send();
    WakePending();
    return mBeat;
}

unsigned CSimDriver::Pause() {
    return Submit([&] { mSink.Pause(); });
}
unsigned CSimDriver::Resume() {
    return Submit([&] { mSink.Resume(); });
}
unsigned CSimDriver::QuitGame() {
    return Submit([&] { mSink.QuitGame(); });
}
unsigned CSimDriver::StopRecording() {
    return Submit([&] { dynamic_cast<CMarshaller&>(mSink).StopRecording(); });
}
unsigned CSimDriver::RequestBet() {
    return Submit([&] { mSink.RequestBet(); });
}
unsigned CSimDriver::RespondToBet(bool accept) {
    return Submit([&] { mSink.RespondToBet(accept); });
}
unsigned CSimDriver::SingleStep() {
    return Submit([&] { mSink.SingleStep(); });
}
unsigned CSimDriver::CreateUnit(unsigned army,const RResId& unit,const SCoordsVec2& position,float heading) {
    return Submit([&] { mSink.CreateUnit(army,unit,position,heading); });
}
unsigned CSimDriver::CreateProp(const char* name,const gpg::Vector3& position) {
    return Submit([&] { mSink.CreateProp(name,position); });
}
unsigned CSimDriver::DestroyEntity(EntId id) {
    return Submit([&] { mSink.DestroyEntity(id); });
}
unsigned CSimDriver::WarpEntity(EntId id,const VTransform& pose) {
    return Submit([&] { mSink.WarpEntity(id,pose); });
}
unsigned CSimDriver::UnitCommand(EntId id,const char* name,const char* value) {
    return Submit([&] { mSink.UnitCommand(id,name,value); });
}
unsigned CSimDriver::IssueCommand(const BVIntSet& ids,const SUnitCommand& order,bool clear,bool immediate) {
    return Submit([&] { mSink.IssueCommand(ids,order,clear,immediate); });
}
unsigned CSimDriver::IssueMobileFactoryCommand(const BVIntSet& ids,const SUnitCommand& order,bool clear) {
    return Submit([&] { mSink.IssueMobileFactoryCommand(ids,order,clear); });
}
unsigned CSimDriver::IssueFactoryCommand(const BVIntSet& ids,const SUnitCommand& order,bool clear) {
    return Submit([&] { mSink.IssueFactoryCommand(ids,order,clear); });
}
unsigned CSimDriver::IssueResearchCommand(const SResearchCommand& command,bool clear) {
    return Submit([&] { mSink.IssueResearchCommand(command,clear); });
}
unsigned CSimDriver::IssueArmyCommand(const SArmyCommand& command) {
    return Submit([&] { mSink.IssueArmyCommand(command); });
}
unsigned CSimDriver::IncreaseCommandCount(int id,int count) {
    return Submit([&] { mSink.IncreaseCommandCount(id,count); });
}
unsigned CSimDriver::DecreaseCommandCount(int id,int count) {
    return Submit([&] { mSink.DecreaseCommandCount(id,count); });
}
unsigned CSimDriver::SetCommandTarget(int id,const SSTITarget& target) {
    return Submit([&] { mSink.SetCommandTarget(id,target); });
}
unsigned CSimDriver::SetCommandType(int id,EUnitCommandType type) {
    return Submit([&] { mSink.SetCommandType(id,type); });
}
unsigned CSimDriver::SetCommandCells(int id,const gpg::fastvector<SOCellPos>& cells,const gpg::Vector3& point) {
    return Submit([&] { mSink.SetCommandCells(id,cells,point); });
}
unsigned CSimDriver::RemoveUnitFromCommand(int id,EntId unit) {
    return Submit([&] { mSink.RemoveUnitFromCommand(id,unit); });
}
unsigned CSimDriver::ExecuteLua(const char* name,const LuaObject& data) {
    return Submit([&] { mSink.ExecuteLua(name,data); });
}
unsigned CSimDriver::SimCallback(const char* name,const LuaObject& data,const BVIntSet& ids) {
    return Submit([&] { mSink.SimCallback(name,data,ids); });
}
unsigned CSimDriver::DoSimCommand(const SimConsoleRequest& command) {
    return Submit([&] { mSink.DoSimCommand(command); });
}
} // namespace Moho
