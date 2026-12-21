#pragma once
#include "ScriptObject.h"
#include "BuildReserve.h"
#include "EntityCategory.h"
#include "LuaVectors.h"
#include <memory>
#include <vector>

namespace gpg { struct Vector3; }

namespace Moho {
class Unit;
class CPlatoon;
class RUnitBlueprint;
class CommandLine;
enum ESquadClass : int;
enum ECompareType : int;
struct CommandUnits;
enum EAlliance : int;
class Sim;
class SimArmy;
class ICommandSpending;
class AiSkirmishStrategicManager;
class RAiSkirmishArchetypeBlueprint;
class AiSkirmishConditions;
class AiSkirmishGlobalUtility;
class NeuralNetwork;
class PositionQuery;
class AiBrainLuaHost;
struct AiBrainSkirmishState;

class CAiBrain : public CScriptObject {                                       // 0x1362c30
public:
    CAiBrain();                                                               // 0x62b6d0
    explicit CAiBrain(SimArmy&);                                              // 0x62b8a0
    ~CAiBrain() override;                                                     // 0x62bc00
    static int InstanceCount();                                               // 0x632a40
    void OnCreate();                                                          // 0x62c060
    void OnSpawnPreBuiltUnits();                                              // 0x62c150
    void SetSkirmishOwner(std::unique_ptr<AiSkirmishGlobalUtility>&);
    gpg::RType* GetClass() const override;                                    // 0x62abc0
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x62abe0
    static void RegisterReflection();
    static CAiBrain* FromRef(gpg::RRef);                                     // 0x64f960
    // Lua callback only. An invalid, expired or unrelated holder raises a Lua error.
    static CAiBrain* Require(lua_State*,int index);                           // 0x64df70
    void SetVictoryCondition(const std::string& text) { mVictoryCondition=text; } // 0x63d880

    bool CanBuild(const Unit&,const char* name) const;                        // 0x62c330
    CUnitCommand* BuildStructure(Unit&,const char*,const gpg::Vector3&,
        const gpg::Vector3& secondary,float degrees,const CommandLine* args=nullptr); // 0x62c3f0
    bool BuildUnit(Unit&,RUnitBlueprint*,int count);                           // 0x62cd20
    bool BuildUnit(Unit&,const char* name,int count);                          // 0x62ce80
    void ReserveBuild(Unit*,CUnitCommand*,Vector2i);                          // 0x62eeb0
    bool CanBuildStructureAt(const gpg::Vector3&,const RUnitBlueprint&,EAlliance ignore,
                             int margin,const CommandLine* args=nullptr);       // 0x62f040
    Unit* FindFactory(const char* name,std::vector<Unit*> candidates) const;   // 0x62c890
    void GetAvailableFactories(CommandUnits&,const gpg::Vector3&,float) const; // 0x62cb20

    CommandUnits GetUnitsAroundPoint(const EntityCategory&,const gpg::Vector3&,float,EAlliance) const; // 0x62cf30
    CommandUnits GetArmyUnitsAroundPoint(const EntityCategory&,const gpg::Vector3&,float,unsigned) const; // 0x62d130
    int GetNumUnitsAroundPoint(const EntityCategory&,const gpg::Vector3&,float,EAlliance) const; // 0x62d300
    int CountEnemyUnitsAlongLine(const EntityCategory&,const gpg::Vector3& from,
                                 const gpg::Vector3& to) const;                // 0x62d660
    int CountAllianceUnits(const EntityCategory&,const gpg::Vector3&,float,bool completeOnly,EAlliance) const; // 0x62d4a0

    gpg::Vector3 BasePosition() const;                                         // 0x62c160
    SimArmy* FindClosestArmyWithBase(EAlliance) const;                         // 0x6468f0
    void SetUpAttackVectorsToArmy(const EntityCategory*);                      // 0x646c00
    void RebuildAttackVectors();                                              // 0x62e200
    std::vector<PointVector> GetAttackVectors() const { return mAttackVectors; } // 0x63d920

    Unit* FindAttackUnit(ECompareType,EAlliance,const EntityCategory&,const gpg::Vector3&) const; // 0x62da50
    PointVector PickBestAttackVector(CPlatoon&,ESquadClass,EAlliance,ECompareType,
        const EntityCategory&,const char* module=nullptr,const char* name=nullptr) const; // 0x62e6d0

    NeuralNetwork& AddNeuralNetwork(const std::string&,int inputs,int hidden,int outputs); // 0x62f940
    NeuralNetwork* FindNeuralNetwork(const std::string&) const;                 // 0x62fa50
    void RemoveNeuralNetwork(const std::string&);                              // 0x62fae0
    void DumpNetData(AiBrainLuaHost&) const;                                    // 0x62fb50
    void LoadNetData();                                                       // 0x62fc80
    void CreateStrategicManager(RAiSkirmishArchetypeBlueprint&);               // 0x6304a0
    AiSkirmishStrategicManager* GetStrategicManager() const;
    AiSkirmishConditions* GetSkirmishConditions() const;
    void StartPositionQuery();                                                // 0x630580
    PositionQuery& NewPositionQuery();                                        // 0x6305f0
    void StartSkirmishConditions();                                           // 0x630510

    // Borrowed from the simulation. Offsets are from the original image.
    SimArmy* mArmy=nullptr;                                                   // +0x34
    SimArmy* mCurrentEnemy=nullptr;                                           // +0x38
    CScriptObject* mPersonality=nullptr;                                      // +0x3c
    std::string mCurrentPlan;                                                 // +0x40
    std::string mVictoryCondition;                                            // +0x5c
    Sim* mSim=nullptr;                                                       // +0xcc
    ICommandSpending* mCommandSpending=nullptr;                               // +0xd4
    CTaskStage* mTaskStages[6]{};                                            // +0xdc..0xf0
    std::vector<PointVector> mAttackVectors;                                  // +0x84
    EntityCategory mAttackCategory;                                           // +0x98
    BuildReserveMap mBuildSites;                                             // +0xc0
    std::unique_ptr<AiBrainSkirmishState> mSkirmish;
};
} // namespace Moho
