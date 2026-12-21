#include "SimCommand.h"
#include "ClientManager.h"
#include "EntityBlueprint.h"
#include "LuaTransfer.h"
#include "UnitCommand.h"
#include "CommandUnits.h"
#include "EntityDB.h"
#include "SimConsole.h"
#include "Unit.h"
#include <cstring>

namespace Moho {
namespace {
// 0x7f2370 writes the element count followed by the IDs in increasing order.
void WriteSelection(gpg::Stream& out,const BVIntSet& ids) {
    out.WriteUInt32(unsigned(ids.Count()));
    for (unsigned i=ids.GetNext(~0u);i!=ids.Max();i=ids.GetNext(i)) out.WriteUInt32(i);
}

// 0x7f27e0. Target tags are a single byte. Only the active payload follows.
void WriteTarget(gpg::Stream& out,const SSTITarget& target) {
    out.PutByte(char(target.mType));
    if (target.mType==STITARGET_Entity) out.WriteUInt32(target.mEntity.value);
    if (target.mType==STITARGET_Position)
        out.WriteBlock(reinterpret_cast<const char*>(&target.mPosition),12);
}

void WriteCells(gpg::Stream& out,const gpg::fastvector<SOCellPos>& cells) {     // 0x7f2890
    static_assert(sizeof(SOCellPos)==4);
    out.WriteUInt32(unsigned(cells.size()));
    if (!cells.empty()) out.WriteBlock(reinterpret_cast<const char*>(cells.begin()),unsigned(cells.size())*4);
}

void WriteCommandData(gpg::Stream& out,const SUnitCommand& cmd) {              // 0x7f2430
    out.WriteUInt32(cmd.mId);
    out.WriteUInt32(cmd.mUnknown04);
    out.PutByte(char(cmd.mType));
    out.WriteUInt32(cmd.mUnknown08);
    WriteTarget(out,cmd.mTarget);
    WriteTarget(out,cmd.mSecondaryTarget);
    out.WriteUInt32(cmd.mFormationId);
    if (cmd.mFormationId!=-1) {
        static_assert(sizeof(cmd.mOrientation)==16);
        out.WriteBlock(reinterpret_cast<const char*>(&cmd.mOrientation),16);
        out.WriteBlock(reinterpret_cast<const char*>(&cmd.mScale),4);
    }
    if (cmd.mBlueprint) {
        const auto& id=cmd.mBlueprint->mBlueprintId;                          // 0x7f0920
        out.WriteBlock(id.c_str(),unsigned(id.size())+1);
    } else out.PutByte(0);
    WriteCells(out,cmd.mCells);
    out.WriteUInt32(cmd.mUnknown70);
    out.WriteUInt32(cmd.mUnknown74);
    out.WriteBlock(reinterpret_cast<const char*>(&cmd.mUnknown78),4);
    out.WriteBlock(reinterpret_cast<const char*>(&cmd.mUnknown7C),4);
    LuaWriteObject(cmd.mData,out);
}
} // namespace

void CMarshaller::SetCommandSource(unsigned source) {
    CMessage message(1);
    CMessageStream(message).PutByte(char(source));
    mClients.Broadcast(message);
}
namespace {
void WriteName(CMessageStream& out,const char* s) {
    out.WriteBlock(s,unsigned(std::strlen(s))+1);
}
void SendControl(IClientManager& clients,uint8_t type) {
    CMessage message(type);
    clients.Broadcast(message);
}
} // namespace

void CMarshaller::CommandSourceTerminated() { SendControl(mClients,2); }
void CMarshaller::CheckSync(const SimChecksum& checksum,unsigned beat) {
    CMessage message(3);
    CMessageStream out(message);
    out.WriteBlock(reinterpret_cast<const char*>(checksum.data()),16);
    out.WriteUInt32(beat);
    mClients.Broadcast(message);
}
void CMarshaller::Pause() { SendControl(mClients,4); }
void CMarshaller::Resume() { SendControl(mClients,5); }
void CMarshaller::QuitGame() { SendControl(mClients,6); }
void CMarshaller::RequestBet() { SendControl(mClients,7); }
void CMarshaller::RespondToBet(bool accept) {
    CMessage message(8);
    CMessageStream(message).PutByte(char(accept));
    mClients.Broadcast(message);
}
void CMarshaller::SingleStep() { SendControl(mClients,9); }

void CMarshaller::CreateUnit(unsigned army,const RResId& bp,const SCoordsVec2& position,float heading) {
    CMessage message(10);
    CMessageStream out(message);
    out.PutByte(char(army));
    WriteName(out,bp.mName.c_str());
    out.WriteBlock(reinterpret_cast<const char*>(&position),8);
    out.WriteBlock(reinterpret_cast<const char*>(&heading),4);
    mClients.Broadcast(message);
}
void CMarshaller::CreateProp(const char* name,const gpg::Vector3& position) {
    CMessage message(11);
    CMessageStream out(message);
    WriteName(out,name);
    out.WriteBlock(reinterpret_cast<const char*>(&position),12);
    mClients.Broadcast(message);
}
void CMarshaller::DestroyEntity(EntId id) {
    CMessage message(12);
    CMessageStream(message).WriteUInt32(id.value);
    mClients.Broadcast(message);
}
void CMarshaller::WarpEntity(EntId id,const VTransform& pose) {
    CMessage message(13);
    CMessageStream out(message);
    out.WriteUInt32(id.value);
    out.WriteBlock(reinterpret_cast<const char*>(&pose),28);
    mClients.Broadcast(message);
}
void CMarshaller::UnitCommand(EntId id,const char* name,const char* value) {
    CMessage message(14);
    CMessageStream out(message);
    out.WriteUInt32(id.value);
    WriteName(out,name);
    WriteName(out,value);
    mClients.Broadcast(message);
}

void CMarshaller::IssueResearchCommand(const SResearchCommand& command,bool clear) {
    CMessage message(0x12);
    CMessageStream out(message);
    out.WriteUInt32(command.mId.value);                                       // 0x7f2650
    out.WriteUInt32(unsigned(command.mUnknown04));
    out.PutByte(char(command.mType));
    out.WriteUInt32(command.mWord8);
    out.WriteUInt32(command.mWordC);
    out.PutByte(char(clear));
    mClients.Broadcast(message);
}
void CMarshaller::IssueArmyCommand(const SArmyCommand& command) {
    CMessage message(0x13);
    CMessageStream out(message);
    out.PutByte(char(command.mType));
    // 0x7f2740 holds the +8 field's address in ESI for both writes.
    // The decoder accepts a distinct sender in the first word.
    out.WriteUInt32(command.mArmy);
    out.WriteUInt32(command.mArmy);
    LuaWriteObject(command.mData,out);
    mClients.Broadcast(message);
}
void CMarshaller::ExecuteLua(const char* name,const LuaObject& data) {
    CMessage message(0x1b);
    CMessageStream out(message);
    WriteName(out,name);
    LuaWriteObject(data,out);
    mClients.Broadcast(message);
}
void CMarshaller::SimCallback(const char* name,const LuaObject& data,const BVIntSet& ids) {
    CMessage message(0x1c);
    CMessageStream out(message);
    WriteName(out,name);
    LuaWriteObject(data,out);
    WriteSelection(out,ids);
    mClients.Broadcast(message);
}

void CMarshaller::Advance(unsigned delta) {
    CMessage message(0);
    CMessageStream(message).WriteUInt32(delta);
    mClients.Broadcast(message);
}
void CMarshaller::StopRecording() {
    if (auto* local=mClients.LocalClient()) local->Send(CMessage(0x1d));
}
void CMarshaller::EjectOthers() {
    mClients.Broadcast(CMessage(0x1e));
}

void CMarshaller::SendOrder(uint8_t type,const BVIntSet& ids,const SUnitCommand& cmd,
                            bool clear,bool immediate) {
    CMessage message(type);
    CMessageStream out(message);
    WriteSelection(out,ids);
    WriteCommandData(out,cmd);
    out.PutByte(char(clear));
    if (type==0xf) out.PutByte(char(immediate));
    mClients.Broadcast(message);
}
void CMarshaller::IssueCommand(const BVIntSet& ids,const SUnitCommand& cmd,
                               bool clear,bool immediate) {                   // 0x7f1480
    SendOrder(0xf,ids,cmd,clear,immediate);
}
void CMarshaller::IssueMobileFactoryCommand(const BVIntSet& ids,const SUnitCommand& cmd,
                                            bool clear) {                     // 0x7f15a0
    SendOrder(0x10,ids,cmd,clear,false);
}
void CMarshaller::IssueFactoryCommand(const BVIntSet& ids,const SUnitCommand& cmd,
                                      bool clear) {                           // 0x7f1690
    SendOrder(0x11,ids,cmd,clear,false);
}

namespace {
void SendPair(IClientManager& clients,uint8_t type,unsigned first,unsigned second) {
    CMessage message(type);
    CMessageStream out(message);
    out.WriteUInt32(first);
    out.WriteUInt32(second);
    clients.Broadcast(message);
}
} // namespace

void CMarshaller::IncreaseCommandCount(int id,int count) {
    SendPair(mClients,0x14,id,count);
}
void CMarshaller::DecreaseCommandCount(int id,int count) {
    SendPair(mClients,0x15,id,count);
}
void CMarshaller::SetCommandTarget(int id,const SSTITarget& target) {
    CMessage message(0x16);
    CMessageStream out(message);
    out.WriteUInt32(id);
    WriteTarget(out,target);
    mClients.Broadcast(message);
}
void CMarshaller::SetCommandType(int id,EUnitCommandType type) {
    SendPair(mClients,0x17,id,type);
}
void CMarshaller::SetCommandCells(int id,const gpg::fastvector<SOCellPos>& cells,
                                 const gpg::Vector3& point) {
    CMessage message(0x18);
    CMessageStream out(message);
    out.WriteUInt32(id);
    WriteCells(out,cells);
    out.WriteBlock(reinterpret_cast<const char*>(&point),12);
    mClients.Broadcast(message);
}
void CMarshaller::RemoveUnitFromCommand(int id,EntId unit) {
    SendPair(mClients,0x19,id,unit.value);
}

void CMarshaller::DoSimCommand(const SimConsoleRequest& request) {
    CMessage message(0x1a);
    CMessageStream stream(message);
    auto* text=request.text.c_str();
    stream.WriteBlock(text,unsigned(std::strlen(text))+1);
    static_assert(sizeof(request.position)==12);
    stream.WriteBlock(reinterpret_cast<const char*>(&request.position),12);
    stream.PutByte(char(request.army));
    WriteSelection(stream,request.selection);
    mClients.Broadcast(message);
}

void SIM_DoSimCommand(Sim& sim,const SimConsoleRequest& request) {
    CommandUnits units;
    const auto& ids=request.selection;
    if (sim.mEntities) {
        for (unsigned i=ids.GetNext(~0u);i!=ids.Max();i=ids.GetNext(i)) {
            auto* entity=sim.mEntities->Find({i});
            if (auto* unit=entity ? entity->AsUnit() : nullptr) units.Insert(unit);
        }
    }
    auto* army=request.army<sim.mArmies.size() ? sim.mArmies[request.army] : nullptr;
    SIM_ExecuteCommand(sim,request.text.c_str(),{&request.position,army,&units});
}
} // namespace Moho
