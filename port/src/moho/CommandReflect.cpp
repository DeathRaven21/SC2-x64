#include "CommandReflect.h"
#include "CommandDBReflect.h"
#include "CommandList.h"
#include "CommandTargetReflect.h"
#include "EntitySet.h"
#include "SimReflect.h"
#include "Unit.h"

namespace Moho {
namespace {
using namespace gpg;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {             // 0x7f48c0, 0x7f48d0
    out->SetUnowned(REF_MakeDynamic(new CUnitCommand),0);
}
void Delete(void* p) { delete static_cast<CUnitCommand*>(p); }               // 0x7f7750

template<class T> void Field(ReadArchive& a,T& value) {
    RRef owner{};
    a.Read(RTYPE_Of<T>(),&value,&owner);
}
template<class T> void Field(WriteArchive& a,T& value) {
    RRef owner{};
    a.Write(RTYPE_Of<T>(),&value,&owner);
}

void Sequence(ReadArchive& a,unsigned& value) {
    int raw{};
    a.ReadInt(&raw);
    value=unsigned(raw);
}
void Sequence(WriteArchive& a,unsigned& value) { a.WriteInt(int(value)); }
void Flag(ReadArchive& a,bool& value) { a.ReadBool(&value); }
void Flag(WriteArchive& a,bool& value) { a.WriteBool(value); }
void Simulation(ReadArchive& a,Sim*& sim,RRef* owner) { ReadSim(a,sim,owner); }
void Simulation(WriteArchive& a,Sim*& sim,RRef* owner) { WriteSim(a,sim,owner); }

// 0x7f8a10, 0x7f8c80. Both callbacks use this order independently of version.
// The database allocates fresh IDs. The +148 byte and dirty flag remain as
// constructed. In particular, +14c follows the entire linked command list.
template<class Archive> void Transfer(Archive* a,void* object,int,RRef*) {
    auto& cmd=*static_cast<CUnitCommand*>(object);
    Field(*a,static_cast<CScriptObject&>(cmd));
    Field(*a,static_cast<Broadcaster<ECommandEvent>&>(cmd));
    RRef owner{};
    Simulation(*a,cmd.mSim,&owner);
    Field(*a,cmd.mConstant);
    Field(*a,cmd.mVariable);
    Field(*a,cmd.mUnits);
    Flag(*a,cmd.mUnknown120);
    Flag(*a,cmd.mUnknown121);
    Field(*a,cmd.mTarget);
    Sequence(*a,cmd.mSequence);
    Flag(*a,cmd.mUnknown14A);
    Flag(*a,cmd.mUnknown14B);
    Field(*a,cmd.mLinked);
    Flag(*a,cmd.mUnknown14C);
    Field(*a,static_cast<WeakPtr<Unit>&>(cmd.mUnit));
    Field(*a,cmd.mData);
}
} // namespace

void COMMAND_RegisterReflection() {
    COMMANDDB_RegisterReflection();
    COMMAND_RegisterList();
    ENTITYSET_RegisterReflection();
    STI_RegisterCommands();
    TARGET_RegisterReflection();
    using namespace gpg;
    static SerConstructHelper<CUnitCommand> create(Construct,Delete);          // 0x107cba0
    static SerSaveLoadHelper<CUnitCommand> fields(Transfer<ReadArchive>,Transfer<WriteArchive>);
}
} // namespace Moho
