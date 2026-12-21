#include "Formation.h"
#include "BlueprintType.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
using namespace gpg;
using Channel=Broadcaster<EFormationdStatus>;

void Define(BlueprintType<IFormationInstance>& t) {                           // 0x626530
    IFormationInstance sample;
    auto* type=RTYPE_Of<Channel>();
    auto* base=static_cast<Channel*>(&sample);
    int offset=int(reinterpret_cast<char*>(base)-reinterpret_cast<char*>(&sample));
    t.AddBase({type->GetName(),type,offset});
}
void Load(ReadArchive* a,void* p,int,RRef*) {                                  // 0x626030, 0x626590
    RRef owner{};
    auto* channel=static_cast<Channel*>(static_cast<IFormationInstance*>(p));
    a->Read(RTYPE_Of<Channel>(),channel,&owner);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                                 // 0x626040, 0x6265e0
    RRef owner{};
    auto* channel=static_cast<Channel*>(static_cast<IFormationInstance*>(p));
    a->Write(RTYPE_Of<Channel>(),channel,&owner);
}
} // namespace

void FORMATION_RegisterReflection() {
    static constexpr REnumValue names[]{
        {FORMATIONSTATUS_FormationUpdated,"FORMATIONSTATUS_FormationUpdated"},
        {FORMATIONSTATUS_FormationAtGoal,"FORMATIONSTATUS_FormationAtGoal"}
    };
    static detail::SerializedEnumInfo status(typeid(EFormationdStatus),"EFormationdStatus",
        ".?AW4EFormationdStatus@Moho@@","FORMATIONSTATUS_",names,2);
    RegisterBroadcaster<EFormationdStatus>(".?AV?$Broadcaster@W4EFormationdStatus@Moho@@@Moho@@",
                                          ".?AV?$Listener@W4EFormationdStatus@Moho@@@Moho@@");
    static BlueprintType<IFormationInstance> formation("IFormationInstance",
        ".?AVIFormationInstance@Moho@@",Define);
    static SerSaveLoadHelper<IFormationInstance> serializer(Load,Save);
}
} // namespace Moho
