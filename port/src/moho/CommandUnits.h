#pragma once
#include "ScopedWeakPtr.h"
#include "gpg/DListNode.h"
#include "gpg/fastvector.h"
#include <utility>

struct lua_State;

namespace Moho {
class LuaObject;
class Entity;
class Unit;
class CUnitCommand;

// An element points at the Entity subobject (+8 in an x86 Unit). The
// referenced units must remain alive until removed from the command.
struct EntitySetBase : gpg::DListNode {
    gpg::DListNode& Link() { return *this; }
    const gpg::DListNode& Link() const { return *this; }
    gpg::fastvector_n<Entity*,4> mMembers;

    EntitySetBase()=default;
    // Copies have independent list nodes. Assignment retains this node's
    // placement and overwrites only the member sequence.
    EntitySetBase(const EntitySetBase& src) : mMembers(src.mMembers) {}       // 0x81a3a0
    EntitySetBase& operator=(const EntitySetBase& src) {
        if (this!=&src) mMembers=src.mMembers;
        return *this;
    }
    ~EntitySetBase() { Unlink(); }
    static bool Before(const Entity*,const Entity*);                           // 0x62aa80
    void Prune();                                                             // 0x781c40
    LuaObject ToLua(lua_State*) const;                                        // 0x781c90
};

struct CommandUnits : EntitySetBase {
    Entity** LowerBound(Unit*);                                               // 0x639c70
    std::pair<Entity**,bool> Insert(Unit*);                                    // 0x630920
    bool Erase(Unit*);                                                         // 0x6a7370
};

void AttachCommand(CUnitCommand&,Unit*,std::vector<ScopedWeakPtr<CUnitCommand>>&,
                   int index=-1);                                             // 0x7f4270
void DetachCommand(CUnitCommand&,Unit*,std::vector<ScopedWeakPtr<CUnitCommand>>&); // 0x7f4420
void AttachCommand(CUnitCommand&,Unit*);                                       // 0x7f4470
void DetachCommand(CUnitCommand&,Unit*);                                       // 0x7f44b0
} // namespace Moho
