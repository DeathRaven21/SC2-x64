#include "ResearchArchive.h"
#include "CommandDBArchive.h"
#include "ResearchDB.h"
#include "SimArmyReflect.h"

namespace Moho {
using namespace gpg;
namespace {
using Archive=detail::CommandDBArchive<CResearchCmdDB,CResearchCommand>;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {             // 0x8b7b60, 0x8b7b70
    out->SetUnowned(REF_MakeDynamic(new CResearchCommand),0);
}

template<class T> void Field(ReadArchive& a,T& value) {
    RRef owner{};
    a.Read(RTYPE_Of<T>(),&value,&owner);
}
template<class T> void Field(WriteArchive& a,T& value) {
    RRef owner{};
    a.Write(RTYPE_Of<T>(),&value,&owner);
}

template<class A> void Transfer(A* a,void* object,int,RRef*) {                // 0x8bb5e0, 0x8bb700
    auto& c=*static_cast<CResearchCommand*>(object);
    Field(*a,static_cast<CScriptObject&>(c));
    Field(*a,static_cast<Broadcaster<EResearchCommandEvent>&>(c));
    RRef sim{},army{};
    if constexpr (std::is_same_v<A,ReadArchive>) {
        ReadSim(*a,c.mSim,&sim);
        ReadSimArmy(*a,c.mArmy,&army);
    } else {
        WriteSim(*a,c.mSim,&sim);
        WriteSimArmy(*a,c.mArmy,&army);
    }
    Field(*a,c.mConstant);
    Field(*a,c.mVariable);
    // mPublished and mDirty keep their constructor values.
}
} // namespace

WriteArchive& WriteOwnedResearchCommand(WriteArchive& a,CResearchCommand* p,RRef* owner) {
    return Archive::WriteOwned(a,p,owner);                                    // 0x8bda90, 0x8bdac0
}
ReadArchive& ReadOwnedResearchCommand(ReadArchive& a,CResearchCommand*& p,RRef* owner) {
    return Archive::ReadOwned(a,p,owner);                                     // 0x8bdaf0
}

void RESEARCH_RegisterArchive() {
    RESEARCH_RegisterCommands();
    RESEARCH_RegisterList();
    ARMY_RegisterSim();
    Archive::Register("CResearchCmdDB",".?AVCResearchCmdDB@Moho@@");
    static SerConstructHelper<CResearchCommand> create(Construct,[](void* p) {
        delete static_cast<CResearchCommand*>(p);                              // 0x8b9f80
    });
    static SerSaveLoadHelper<CResearchCommand> fields(Transfer<ReadArchive>,Transfer<WriteArchive>);
}
} // namespace Moho
