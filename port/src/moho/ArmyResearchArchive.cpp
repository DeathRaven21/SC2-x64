#include "ArmyResearchArchive.h"
#include "ArmyResearch.h"
#include "BlueprintType.h"
#include "gpg/RMapType.h"

namespace Moho {
namespace {
using namespace gpg;
using Modifiers=std::map<unsigned,EntityCategory>;

void Load(ReadArchive* a,void* p,int,RRef*) {                                // 0x80b2e0, 0x81a660
    auto& def=*static_cast<ResearchDef*>(p);
    a->ReadUInt(&def.mLevel);
    a->ReadUInt(&def.mFlags);
    RRef owner{};
    a->Read(RTYPE_Of<Modifiers>(),&def.mModifiers,&owner);
    a->ReadString(&def.mName);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                               // 0x80b2f0, 0x81a6d0
    auto& def=*static_cast<ResearchDef*>(p);
    a->WriteUInt(def.mLevel);
    a->WriteUInt(def.mFlags);
    RRef owner{};
    a->Write(RTYPE_Of<Modifiers>(),&def.mModifiers,&owner);
    a->WriteString(def.mName);
}
} // namespace

void RESEARCH_RegisterArmyArchive() {
    RESEARCH_RegisterCommands();
    ENTITYCATEGORY_RegisterReflection();
    static BlueprintType<ResearchDef> record("ResearchDef",".?AUResearchDef@Moho@@",
        [](auto& t) { t.Copyable(); });                                      // 0x80b160
    static SerSaveLoadHelper<ResearchDef> fields(Load,Save);
    static RMapType<unsigned,EntityCategory> modifiers(                        // 0x818cf0
        ".?AV?$map@IV?$BVSet@PBVRBlueprint@Moho@@UEntityCategoryHelper@2@@Moho@@"
        "U?$less@I@std@@V?$allocator@U?$pair@$$CBIV?$BVSet@PBVRBlueprint@Moho@@"
        "UEntityCategoryHelper@2@@Moho@@@std@@@4@@std@@");
    static RMapType<unsigned,ResearchDef> definitions(                          // 0x818d50
        ".?AV?$map@IUResearchDef@Moho@@U?$less@I@std@@V?$allocator@U?$pair@"
        "$$CBIUResearchDef@Moho@@@std@@@4@@std@@");
    static RMapType<unsigned,SResearchSyncInfo> changes(                       // 0x818db0
        ".?AV?$map@IUSResearchSyncInfo@Moho@@U?$less@I@std@@V?$allocator@U?$pair@"
        "$$CBIUSResearchSyncInfo@Moho@@@std@@@4@@std@@");
}
} // namespace Moho
