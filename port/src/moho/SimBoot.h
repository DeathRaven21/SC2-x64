#pragma once
#include "Sim.h"
#include "SimSession.h"
#include <memory>
#include <vector>

namespace gpg { class BdfIO; class ReadArchive; class WriteArchive; }

namespace Moho {
class LuaInitGroups;
class ScriptState;
class RRuleGameRulesImpl;
class SimulationMap;
struct LaunchInfoBase;
struct LaunchInfoNew;
class SimSession;
class SimScriptHost;
struct SimLogFiles;

// Host resources are borrowed. A supplied sync log is already open and
// remains owned by the caller. The optional loaders are used by headless
// hosts that supply script or terrain data without a virtual file mount.
struct SimInit {
    const char* mapName=nullptr;
    LuaInitGroups* groups=nullptr;
    gpg::BdfIO* files=nullptr;
    std::FILE* log=nullptr;
    bool navDesync=false;
    bool (*script)(lua_State*,const char*)=nullptr;
    bool (*terrain)(STIMap&,lua_State*)=nullptr;
    SimScriptHost* scriptHost=nullptr;
    const SimLogFiles* syncLog=nullptr;
};

std::string SIM_LogName(const std::string& directory,unsigned beat);           // 0x873930
class SimBoot;
SimBoot* SIM_OwnerFromLua(lua_State*);
Sim* SIM_FromLua(lua_State*);
void WriteSimUtilities(gpg::WriteArchive&,const Sim&);
void WriteSimDecals(gpg::WriteArchive&,Sim&);
void WriteSimEffects(gpg::WriteArchive&,const Sim&);

class CArmyImpl;
class LuaObject;
struct ArmyLaunchInfo;

// Lifetime owner for the Sim and its script-visible armies. InitializeMap
// takes the launch map and creates the script state. Rules and any externally
// installed services must remain valid until shutdown finishes.
class SimBoot {
public:
    SimBoot();
    ~SimBoot();                                                              // 0x878260
    SimBoot(const SimBoot&)=delete;
    SimBoot& operator=(const SimBoot&)=delete;
    Sim& State() { return mSim; }
    const Sim& State() const { return mSim; }
    STIMap* SessionMap() { return mMap.get(); }
    AiSkirmishGlobalUtility& EnsureSkirmish();
    // Fresh games take the map, set up global script callbacks and run
    // initial collections before the first beat. Loading saved games has
    // separate archive requirements and does not use the new-game path.
    void Launch(LaunchInfoNew&,RRuleGameRulesImpl&,const SimInit&,
                const SimSessionOptions& = {});                               // 0x873980
    void InitializeMap(LaunchInfoBase&,RRuleGameRulesImpl&,const SimInit&);    // 0x873a30
    bool NavDesync() const { return mNavDesync; }
    void SetupSession(const LaunchInfoNew&,const SimSessionOptions& = {});    // 0x874c90
    // A component archive may supply army slots up front through launch.
    // For an owned army list, leave launch.mArmies empty and call ReadArmies.
    // Call FinishRestore only once the complete graph has been read.
    // Full restores read the three AI utility owners from the stream.
    // Component callers can instead seed them from the launch map.
    void PrepareRestore(const LaunchInfoNew&,const SimSessionOptions& = {});
    void PrepareRestore(const LaunchInfoNew&,bool hasSkirmish,const SimSessionOptions& = {});
    void ReadFields(gpg::ReadArchive&,int version);                           // 0x88b010
    void ReadMapAreas(gpg::ReadArchive&);
    void ReadArmies(gpg::ReadArchive&);
    void ReadDecals(gpg::ReadArchive&);
    void ReadEffects(gpg::ReadArchive&);
    void ReadUtilities(gpg::ReadArchive&);
    void FinishRestore();
    void DestroySession();                                                     // 0x878010
    void CreateArmies(const std::vector<ArmyLaunchInfo>&,const std::vector<LuaObject>& setup,
                      const LuaObject& options);                             // 0x878e80
    void InitializePrebuiltUnits(const LuaObject& options);                    // 0x879120
private:
    void ReadServices(gpg::ReadArchive&);
    void ReadEntities(gpg::ReadArchive&,int version);
    void AllocateSession(const LaunchInfoNew&,const SimSessionOptions&,bool restoring);
    void ClearArmies();
    void ClearSkirmish();
    std::unique_ptr<ScriptState> mScript;
    std::unique_ptr<STIMap> mMap;
    Sim mSim;
    std::unique_ptr<SimulationMap> mTerrain;
    std::string mMapName;
    bool mNavDesync=false;
    bool mAttached=false;
    std::unique_ptr<AiSkirmishGlobalUtility> mSkirmish;
    std::vector<std::unique_ptr<CArmyImpl>> mArmies;
    std::unique_ptr<SimSession> mSession;
    gpg::BdfIO* mFiles=nullptr;
};
} // namespace Moho
