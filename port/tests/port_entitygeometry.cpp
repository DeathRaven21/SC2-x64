#include "ai_brain_lua.h"
#include "entitygeometry_fixture.h"
#include "../src/moho/EntityGeometryLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/Unit.h"

namespace entitygeometry {
using namespace aibrain64;
struct Native : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    EntityGeometryBindings methods{game.groups};
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    RUnitBlueprint bp{"geometry",&spec};
    Unit actor;
    Entity plain;

    Native() {
        game.Describe("GetPositionXYZ","moho.entity_methods",true);
        game.Initialize(init);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        Check(plain.CScriptObject::Attach(Global(game.L,"plain")));
        actor.mConstant.mBlueprint=plain.mConstant.mBlueprint=&bp;
        actor.mSpatial=std::make_unique<EntitySpatialState>();
        plain.mSpatial=std::make_unique<EntitySpatialState>();
    }
    void Play(const Case& c) {
        actor.mUnitVariable.mUnknown20=std::uint64_t(c.states)<<32;
        bp.mSizeY=c.height;
        bp.mFootprint.mSizeX=c.size[0];bp.mFootprint.mSizeZ=c.size[1];
        bp.mAltFootprint.mSizeX=c.size[2];bp.mAltFootprint.mSizeZ=c.size[3];
        for (U i=0;i<2;++i) {
            Entity& e=i ? plain:static_cast<Entity&>(actor);
            e.mVariable.mUnknown115=(c.n>>i)&1;
            e.mVariable.mUnknown117=(c.n>>(i+3))&1;
            auto* r=c.rotation;
            e.mVariable.mTransform28={{r[0],r[1],r[2],r[3]},c.position};
            e.mPendingCoords={e.mVariable.mTransform28.rotation,c.pending};
            Vec offset{1,2,3};
            auto& shape=e.mSpatial->collision;
            shape.reset();
            if ((c.n+i)%3==1) {
                draw::Box3f box{c.position,{{0,0,1},{0,1,0},{-1,0,0}},{1,c.height,4}};
                shape=std::make_unique<DColPrimBox>(box,offset);
            } else if ((c.n+i)%3==2) {
                gpg::Sphere sphere{c.position,c.height};
                shape=std::make_unique<DColPrimSphere>(sphere,offset);
            }
        }
        aibrain64::Run(game.vm,"sample("+std::to_string(c.n)+")");
        std::puts(Result(game.vm).c_str());
    }
};
} // namespace entitygeometry
int main(int argc,char** argv) { return entitygeometry::Run<entitygeometry::Native>(argc,argv); }
