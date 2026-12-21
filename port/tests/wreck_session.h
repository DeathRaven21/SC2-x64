#pragma once
#include "freshmodel.h"
#include "wreckage_fixture.h"
#include "../src/moho/EntityAppearanceLua.h"
#include "../src/moho/EntityIdentityLua.h"
#include "../src/moho/EntityLifeLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntityQueryLua.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/EntityStateLua.h"
#include "../src/moho/Prop.h"
#include "../src/moho/PropLua.h"
#include "../src/moho/ReclaimLua.h"
#include "../src/moho/TerrainLua.h"

namespace wreckage {
using namespace Moho;
struct Forms {
    ReclaimLuaBindings reclaim;
    EntityQueryBindings queries;
    EntityAppearanceBindings appearance;
    EntityIdentityBindings identity;
    TerrainLuaBindings terrain;
    PropLuaBindings props;
    EntityStateBindings state;
    EntityLifeBindings life;
    explicit Forms(LuaInitGroups& g)
        :reclaim(g),queries(g),appearance(g),identity(g),terrain(g),props(g),state(g),life(g) {}
};

inline void Install(Sim& s,const Trial& d) {
    Verify(EntityMethods().Get(s.mLua).Push());
    lua_setglobal(s.mLua,"entity_methods");
    Verify(PropMethods().Get(s.mLua).Push());
    lua_setglobal(s.mLua,"prop_methods");
    freshscript::Probe(s.mLua,d.setup);
}
} // namespace wreckage
