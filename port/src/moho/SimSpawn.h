#pragma once
#include "LuaObject.h"
#include "TransformReflect.h"
#include <map>
#include <memory>

namespace Moho {
class SimArmy;
class Sim;
class Entity;
class Unit;
class RUnitBlueprint;

struct SUnitCreationData {
    SUnitCreationData(SimArmy&,RUnitBlueprint&,const VTransform&,int mode=0,
                      Unit* builder=nullptr,bool flag=true,const LuaObject& data={}); // 0x63d6e0
    SUnitCreationData(SimArmy&,RUnitBlueprint&,const gpg::Vector3&,int mode,
                      Unit* builder,bool flag,const LuaObject& data={});      // 0x6bed30
    SimArmy* mArmy;
    RUnitBlueprint* mBlueprint;
    VTransform mPose;
    bool mFlag24=true,mFlag25;
    int mMode;
    Unit* mBuilder;
    bool mFlag30;
    LuaObject mData;                                                          // +0x34
};

class SimSpawnService {
public:
    SimSpawnService();
    SimSpawnService(const SimSpawnService&)=delete;
    SimSpawnService& operator=(const SimSpawnService&)=delete;
    virtual ~SimSpawnService();

    // A service owns entities for one simulation. Destroy this owner and
    // drain the database before releasing the simulation, spatial index,
    // script state, armies or blueprints used by those entities.
    Entity* Adopt(std::unique_ptr<Entity>);
    bool Retire(Entity&);                                                     // 0x760110
    std::size_t ActiveCount() const { return mActive.size(); }

    Unit* CreateUnit(const SUnitCreationData&,bool notify=true);              // 0x87bd40
    // Upgrade directly constructs the replacement without the cap check.
    // The simulation owns created units. Borrow creation data only for
    // the duration of this call.
    virtual Unit* ConstructUnit(const SUnitCreationData&);                     // 0x7958b0
private:
    friend struct EntityDBArchive;
    Sim* mOwner=nullptr;
    std::map<unsigned,std::unique_ptr<Entity>> mActive;
};
} // namespace Moho
