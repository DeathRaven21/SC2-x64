#include "CommandDecoder.h"
#include "SimPrecision.h"
#include "GameRules.h"
#include "LuaTransfer.h"
#include "../gpg/FloatMath.h"
#include <utility>
#include <cstring>

namespace Moho {
namespace {
// A packet string must end inside this message. ReadCString also serves
// streams where an end-of-file terminator is allowed.
bool ReadName(CMessageStream& in,std::string& value) {
    if (in.AtEnd() || !std::memchr(in.mReadPos,0,in.mReadEnd-in.mReadPos)) return false;
    value=in.ReadCString();
    return true;
}

// 0x7efa10. The first and last IDs normally set the bounds of the bit vector
// before we fill the interior. The original accepts repeats and arbitrary order.
bool ReadSelection(CMessageStream& stream,BVIntSet& selection) {
    uint32_t n;
    if (!stream.ReadUInt32(n) || n>unsigned(stream.mReadEnd-stream.mReadPos)/4) return false;
    if (!n) return true;
    gpg::fastvector_n<unsigned,4> ids;                                         // 0x7f05d0
    ids.resize(n,0u);
    if (stream.ReadBlock(reinterpret_cast<char*>(ids.begin()),n*4)!=n*4) return false; // 0x7f0750
    // BVIntSet rounds the exclusive upper bound to the next multiple of 32.
    for (unsigned id:ids) if (id>=0xffffffe0u) return false;
    selection.Add(ids.begin()[0]);
    if (n>1) selection.Add(ids.begin()[n-1]);                                 // 0x7f0500
    for (unsigned i=1;i+1<n;++i) selection.Add(ids.begin()[i]);
    return true;
}


bool ReadTarget(CMessageStream& in,SSTITarget& target) {                      // 0x7f03a0
    uint8_t tag;
    if (!in.ReadUInt8(tag)) return false;
    target={STITARGET_None,{0xf0000000u},{}};
    if (tag==STITARGET_Entity) {
        target.mType=STITARGET_Entity;
        return in.ReadUInt32(target.mEntity.value);
    }
    if (tag==STITARGET_Position) {
        target.mType=STITARGET_Position;
        return in.ReadBlock(reinterpret_cast<char*>(&target.mPosition),12)==12;
    }
    return true;
}

bool ReadCells(CMessageStream& in,gpg::fastvector<SOCellPos>& cells) {          // 0x7f0490
    uint32_t n;
    if (!in.ReadUInt32(n) || n>unsigned(in.mReadEnd-in.mReadPos)/4) return false;
    cells.resize(n,{INT16_MIN,INT16_MIN});
    return !n || in.ReadBlock(reinterpret_cast<char*>(cells.begin()),4*n)==4*n; // 0x7f07d0
}

bool ReadWord(CMessageStream& in,int& word) {
    static_assert(sizeof(int)==4);
    return in.ReadBlock(reinterpret_cast<char*>(&word),4)==4;
}
bool ReadFloat(CMessageStream& in,float& value) {
    return in.ReadBlock(reinterpret_cast<char*>(&value),4)==4;
}

bool ReadCommandData(CMessageStream& in,SUnitCommand& cmd,RRuleGameRules* rules,
                     lua_State* state) {                                      // 0x7efb40
    uint8_t type;
    if (!ReadWord(in,cmd.mId) || !ReadWord(in,cmd.mUnknown04) ||
        !in.ReadUInt8(type) || !ReadWord(in,cmd.mUnknown08)) return false;
    cmd.mType=EUnitCommandType(type);
    for (auto* target:{&cmd.mTarget,&cmd.mSecondaryTarget}) {
        if (!ReadTarget(in,*target)) return false;
        auto& p=target->mPosition;
        p={gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
    }
    if (!ReadWord(in,cmd.mFormationId)) return false;
    if (cmd.mFormationId!=-1 &&
        (in.ReadBlock(reinterpret_cast<char*>(&cmd.mOrientation),16)!=16 ||
         !ReadFloat(in,cmd.mScale))) return false;
    std::string id;
    if (!ReadName(in,id)) return false;
    if (!id.empty()) {
        if (!rules) return false;
        cmd.mBlueprint=rules->FindEntity(RResId(id.c_str()));
    }
    if (!ReadCells(in,cmd.mCells) || !ReadWord(in,cmd.mUnknown70) ||
        !ReadWord(in,cmd.mUnknown74) || !ReadFloat(in,cmd.mUnknown78) ||
        !ReadFloat(in,cmd.mUnknown7C) || !state || in.AtEnd()) return false;
    cmd.mData=LuaReadObject(in,state);
    return true;
}

bool DecodeOrderEdit(uint8_t type,CMessageStream& stream,ICommandSink& sink) {
    int first,second;
    if (!ReadWord(stream,first)) return false;
    if (type==0x16) {                                                         // 0x7ef450
        SSTITarget target;
        if (!ReadTarget(stream,target)) return false;
        sink.SetCommandTarget(first,target);
        return true;
    }
    if (type==0x18) {                                                         // 0x7ef530
        gpg::fastvector_n<SOCellPos,4> cells;
        gpg::Vector3 position;
        if (!ReadCells(stream,cells) ||
            stream.ReadBlock(reinterpret_cast<char*>(&position),12)!=12) return false;
        sink.SetCommandCells(first,cells,position);
        return true;
    }
    if (!ReadWord(stream,second)) return false;
    switch (type) {
    case 0x14: sink.IncreaseCommandCount(first,second);break;                  // 0x7ef350
    case 0x15: sink.DecreaseCommandCount(first,second);break;                  // 0x7ef3d0
    case 0x17: sink.SetCommandType(first,EUnitCommandType(second));break;       // 0x7ef4b0
    case 0x19: sink.RemoveUnitFromCommand(first,{unsigned(second)});break;      // 0x7ef620
    default: return false;
    }
    return true;
}

bool DecodeOrder(uint8_t type,CMessageStream& stream,ICommandSink& sink,
                 RRuleGameRules* rules,lua_State* state) {
    BVIntSet ids;
    SUnitCommand cmd;
    uint8_t clear,immediate;
    if (!ReadSelection(stream,ids) || !ReadCommandData(stream,cmd,rules,state) ||
        !stream.ReadUInt8(clear)) return false;
    switch (type) {
    case 0xf:                                                                  // 0x7eef80
        if (!stream.ReadUInt8(immediate)) return false;
        sink.IssueCommand(ids,cmd,clear!=0,immediate!=0);
        break;
    case 0x10: sink.IssueMobileFactoryCommand(ids,cmd,clear!=0);break;          // 0x7ef080
    case 0x11: sink.IssueFactoryCommand(ids,cmd,clear!=0);break;                // 0x7ef150
    default: return false;
    }
    return true;
}

bool DecodeSimCommand(CMessageStream& stream,ICommandSink& sink) {             // 0x7ef8a0
    SimConsoleRequest request;
    if (!ReadName(stream,request.text)) return false;
    uint8_t army;
    if (stream.ReadBlock(reinterpret_cast<char*>(&request.position),12)!=12 ||
        !stream.ReadUInt8(army) || !ReadSelection(stream,request.selection)) return false;
    request.army=army;
    sink.DoSimCommand(request);
    return true;
}
} // namespace

CDecoder::CDecoder(ICommandSink& sink,std::unique_ptr<gpg::Stream> replay,
                   RRuleGameRules* rules,lua_State* lua)
    : mSink(sink),mReplay(std::move(replay)),mRules(rules),mLua(lua) {}
CDecoder::~CDecoder()=default;

void CDecoder::Receive(CMessage& message,CMessageDispatcher&) {
    if (mReplay) mReplay->WriteBlock(message.Data(),message.Size());
    SimPrecision precision;
    Decode(message);
}

bool CDecoder::Decode(const CMessage& message) {
    if (message.Size()<CMessage::HeaderSize) return false;
    CMessageStream stream(message);
    switch (message.Type()) {
    case 0: {                                                                 // 0x7ee9a0
        if (mReplay) mReplay->VirtFlush();
        uint32_t delta;
        if (!stream.ReadUInt32(delta)) return false;
        mSink.Advance(delta);
        return true;
    }
    case 1: {                                                                 // 0x7ee9f0
        uint8_t source;
        if (!stream.ReadUInt8(source)) return false;
        mSink.SetCommandSource(source);
        return true;
    }
    case 2: mSink.CommandSourceTerminated();return true;
    case 3: {                                                                 // 0x7eea50
        SimChecksum checksum;
        unsigned beat;
        if (stream.ReadBlock(reinterpret_cast<char*>(checksum.data()),16)!=16 ||
            !stream.ReadUInt32(beat)) return false;
        mSink.CheckSync(checksum,beat);
        return true;
    }
    case 4: mSink.Pause();return true;
    case 5: mSink.Resume();return true;
    case 6: mSink.QuitGame();return true;
    case 7: mSink.RequestBet();return true;
    case 8: {                                                                 // 0x7eeb20
        uint8_t value;
        if (!stream.ReadUInt8(value)) return false;
        mSink.RespondToBet(value!=0);
        return true;
    }
    case 9: mSink.SingleStep();return true;
    case 10: {                                                                // 0x7eeb70
        uint8_t army;
        if (!stream.ReadUInt8(army)) return false;
        std::string name;
        if (!ReadName(stream,name)) return false;
        SCoordsVec2 where;
        float heading;
        if (stream.ReadBlock(reinterpret_cast<char*>(&where),8)!=8 ||
            !ReadFloat(stream,heading)) return false;
        mSink.CreateUnit(army,RResId(name.c_str()),where,gpg::LoadX87(heading));
        return true;
    }
    case 11: {                                                                // 0x7eecb0
        std::string name;
        if (!ReadName(stream,name)) return false;
        gpg::Vector3 where;
        if (stream.ReadBlock(reinterpret_cast<char*>(&where),12)!=12) return false;
        mSink.CreateProp(name.c_str(),where);
        return true;
    }
    case 12: {                                                                // 0x7eed70
        EntId id;
        if (!stream.ReadUInt32(id.value)) return false;
        mSink.DestroyEntity(id);
        return true;
    }
    case 13: {                                                                // 0x7eedc0
        EntId id;
        VTransform pose;
        if (!stream.ReadUInt32(id.value) || stream.ReadBlock(reinterpret_cast<char*>(&pose),28)!=28)
            return false;
        mSink.WarpEntity(id,pose);
        return true;
    }
    case 14: {                                                                // 0x7eee80
        EntId id;
        if (!stream.ReadUInt32(id.value)) return false;
        std::string name;
        if (!ReadName(stream,name)) return false;
        std::string value;
        if (!ReadName(stream,value)) return false;
        mSink.UnitCommand(id,name.c_str(),value.c_str());
        return true;
    }
    case 0x12: {                                                              // 0x7ef220, 0x7f00e0
        SResearchCommand cmd(0,0);
        uint8_t type,clear;
        if (!stream.ReadUInt32(cmd.mId.value) || !ReadWord(stream,cmd.mUnknown04) ||
            !stream.ReadUInt8(type) || !stream.ReadUInt32(cmd.mWord8) ||
            !stream.ReadUInt32(cmd.mWordC) || !stream.ReadUInt8(clear)) return false;
        cmd.mType=EResearchCommandType(type);
        mSink.IssueResearchCommand(cmd,clear!=0);
        return true;
    }
    case 0x13: {                                                              // 0x7ef280, 0x7f01f0
        SArmyCommand cmd;
        uint8_t type;
        if (!stream.ReadUInt8(type) || !stream.ReadUInt32(cmd.mSender) ||
            !stream.ReadUInt32(cmd.mArmy) || !mLua || stream.AtEnd()) return false;
        cmd.mType=EArmyCommandType(type);
        cmd.mData=LuaReadObject(stream,mLua);
        mSink.IssueArmyCommand(cmd);
        return true;
    }
    case 0x1b:
    case 0x1c: {                                                              // 0x7ef6a0, 0x7ef780
        std::string name;
        if (!ReadName(stream,name)) return false;
        if (!mLua || stream.AtEnd()) return false;
        auto data=LuaReadObject(stream,mLua);
        if (message.Type()==0x1b) mSink.ExecuteLua(name.c_str(),data);
        else {
            BVIntSet ids;
            if (!ReadSelection(stream,ids)) return false;
            mSink.SimCallback(name.c_str(),data,ids);
        }
        return true;
    }
    case 0xf: case 0x10: case 0x11:
        return DecodeOrder(message.Type(),stream,mSink,mRules,mLua);
    case 0x14: case 0x15: case 0x16: case 0x17: case 0x18: case 0x19:
        return DecodeOrderEdit(message.Type(),stream,mSink);
    case 0x1a: return DecodeSimCommand(stream,mSink);
    case 0x1d: mReplay.reset();return true;                                   // 0x7ef9d0
    case 0x1e:                                                                 // 0x7ef9f0
        mReplay.reset();
        mSink.EjectOthers();
        return true;
    default: return false;
    }
}
} // namespace Moho
