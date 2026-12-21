#pragma once
#include <map>
#include <string>
#include <vector>

namespace gpg { class RType; struct RRef; }
namespace Moho {
class RUnitBlueprint;
class Sim;
class Unit;

class AiConstructionUtility {
public:
    using StringMap=std::map<std::string,std::string>;

    AiConstructionUtility()=default;                                         // 0x90b370
    explicit AiConstructionUtility(Sim& sim) : mSim(&sim) {}                 // 0x90b950
    static void RegisterArchive();
    gpg::RType* GetClass() const;                                            // 0x90b330
    gpg::RRef GetDerivedObjectRef();                                         // 0x90b350
    void Initialize();                                                       // 0x90bac0
    RUnitBlueprint* FindTemplate(const std::string& type) const;              // 0x90c140
    std::string BuildingId(const std::string& type,unsigned faction) const;    // 0x90c1d0
    static unsigned FactionIndex(const Unit&);                               // 0x90c290

    Sim* mSim=nullptr;                                                       // +0x04
    StringMap mBuildingIdToType;                                             // +0x08
    std::vector<StringMap> mBuildingTypeToId;                                // +0x14
    std::map<std::string,RUnitBlueprint*> mTemplates;                         // +0x24
    bool mInitialized=false;                                                 // +0x30
};
} // namespace Moho
