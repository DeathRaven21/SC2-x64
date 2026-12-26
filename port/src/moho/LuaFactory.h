#pragma once
#include "LuaObject.h"

namespace Moho {

// The PC save records the simulation's prototype cache using the original
// factory IDs. Those IDs belong to the file format. Our live indices still
// follow first use, which can differ between binaries and between runs.
enum class LuaSaveSlot : unsigned {
    Prefetch=2, ScriptObject=3, Vector=4, EntityCategory=6,
    BuilderArm=7, Manipulator=8, Brain=9, Navigator=10,
    Personality=11, Blip=12, Entity=13, Attacker=14,
    Effect=15, Unit=16, ScriptTask=17, Aim=18,
    Attachment=19, Collision=20, FootPlant=21, Animation=22,
    Rotate=23, Slave=24, Slide=25, Storage=26,
    Thrust=27, Turn=28, Decal=29, CollisionBeam=30,
    Projectile=31, Prop=32, Fall=33, Sink=34,
    Weapon=35, Command=36, Platoon=37, Damage=38,
    Economy=39, ScriptEvent=40, Shield=41, Research=42,
    ResearchTask=43, SkirmishBase=44,
};

// A factory has one numeric index shared by all states. Each state caches
// the result of Create independently, in __factory_objects[index].
class LuaFactory {
public:
    LuaFactory();
    explicit LuaFactory(LuaSaveSlot);
    static LuaObject SaveCache(const LuaObject& live);

    LuaFactory(const LuaFactory&) = delete;
    LuaFactory& operator=(const LuaFactory&) = delete;
    virtual ~LuaFactory() = default;
    LuaObject Get(lua_State*) const;                                          // 0x500cb0
    int Index() const { return mIndex; }
private:
    virtual LuaObject Create(lua_State*) const = 0;
    int mIndex;
};

// The first call on a state leaves the registry lookup's nil on the stack.
// Subsequent calls leave the stack unchanged. LuaFactory::Get preserves this.
LuaObject LuaRefMetatable(lua_State*);                                        // 0x5090f0
class LuaMetatableFactory final : public LuaFactory {
public:
    using LuaFactory::LuaFactory;
private:
    LuaObject Create(lua_State* state) const override {                       // 0x4d23f0
        return LuaRefMetatable(state);
    }
};

// Only types already exposed to this VM may be constructed by script
// text archives. Binary saves use the engine reflection registry.
void LuaRegisterUserDataType(lua_State*,gpg::RType*);
bool LuaHasUserDataType(lua_State*,gpg::RType*);

// Push one userdata containing [RType*, object]. The caller installs the
// metatable. A missing placement constructor throws LuaRuntimeError.
LuaObject::Storage LuaPushDefault(lua_State*,gpg::RType*);                     // 0x509240

// Push one userdata copied by the reflected placement-copy slot.
// If that slot throws there is no residual userdata on the Lua stack.
LuaObject::Storage LuaPushCopy(lua_State*,gpg::RRef source);                  // 0x5092d0

} // namespace Moho
