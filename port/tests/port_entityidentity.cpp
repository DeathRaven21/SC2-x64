#include "transfer_lua.h"
#include "entityidentity_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/Prop.h"
#include "../src/moho/Projectile.h"

namespace identity {
struct Catalog : Rules {
    RUnitBlueprint *parent=nullptr,*child=nullptr;
    EntityCategory none;
    const EntityCategory& LookupCategory(const char*) const override { return none; }
    REntityBlueprint* FindEntity(const RResId& id) override {
        return id.mName=="parent"?parent:id.mName=="child"?child:nullptr;
    }
};
struct World : transferlua::Native {
    Catalog catalog;
    Prop prop;
    Projectile projectile;
    ReconBlip blip{&sim};
    EntityDB db;
    std::unique_ptr<CAiTransportImpl> carrier;
    explicit World(const Trial& q):transferlua::Native(q) {
        Check(!vm.Run(tables,"@identity"));
        lua_getglobal(L,"prop");Check(prop.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        lua_getglobal(L,"projectile");Check(projectile.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        catalog.parent=&maker;catalog.child=&bp;
        sim.mRules=&catalog;sim.mEntities=&db;
        builder.mConstant.mEntity.value=q.Id(0);
        actor.mArmy=&target;
        actor.mConstant.mEntity.value=q.Id(1);
        lua_getglobal(L,"blip");Check(blip.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        blip.mArmy=&army;blip.mConstant.mEntity.value=0xaffeaffeu;
        blip.mConstant.mBlueprint=&bp;
        builder.mVariable.mTransform28.position={4.f,-800.f,3.f};
        actor.mVariable.mTransform28.position={q.X(),700.f,q.Z()};
        blip.mVariable.mTransform28.position={1.f,900.f,-1.f};
        blip.mSource.Set(q.Missing()?nullptr:&actor);
        builder.mAttachedEntities.clear();
        for (U i=0;i<3;++i) {
            auto& u=guards[i];
            u.mArmy=i==1?static_cast<Army*>(&target):&army;
            u.mConstant.mEntity.value=q.Id(i+2);
            Attach(u,names[i]);
            if (q.Cargo(i)) builder.mAttachedEntities.emplace_back(&u);
        }
        carrier=std::make_unique<CAiTransportImpl>(builder);
        builder.mTransport=carrier.get();
        if (q.Ownerless()) builder.mArmy=nullptr;
    }
    ~World() {
        builder.mArmy=&army;builder.mTransport=nullptr;
        carrier.reset();sim.mEntities=nullptr;sim.mRules=&rules;
    }
    void Run(const Trial& q) {
        Category("selection",q.Mask());
        Check(!vm.Run(identity::script,"@identity"));
        // Coroutine returns must reach the calling stack and leave the root balanced.
        Check(!vm.Run(R"(
            assert(coroutine.resume(coroutine.create(function()
                assert(IsUnit(actor)==actor and IsBlip(blip)==blip)
                assert(IsProjectile(projectile)==projectile and IsProp(prop)==prop)
            end)))
        )","@identity-thread"));
        Check(!lua_gettop(L));
    }
};
} // namespace identity
int main(int argc,char** argv) {
    Moho::CAiBrain::RegisterReflection();
    Moho::Prop::RegisterReflection();
    Moho::Projectile::RegisterReflection();
    return identity::Run<identity::World>(argc,argv);
}
