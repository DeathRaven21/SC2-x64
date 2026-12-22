#pragma once
#include "../src/moho/BatchCache.h"
#include "../src/moho/Camera.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/EntityCategory.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/LuaObject.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/ProjectileTrails.h"
#include "../src/moho/UserFrame.h"
#include "projectileview_fixture.h"

namespace projectileview {
using namespace Moho;
struct Submission final : draw::ProjectileIndicatorTarget,PrimitiveBatch {
    BatchTextureCache cache;
    PrimitiveBatch& Queue() override { return *this; }
    void Select(const char* name) override { std::printf("%s ",name); }
    draw::IconTexture File(const char* name) override {
        return Lookup(name) ? cache.Solid(~0u):nullptr;
    }
    draw::IconTexture Solid(U color) override { return cache.Solid(color); }
    void Bind(const draw::IconTexture& texture) override {
        Print(static_cast<const CD3DSolidBatchTexture&>(*texture).Color());
    }
    void Submit() override {
        geometry::Trace(mTopology,mVertices.data(),unsigned(mVertices.size()),mIndices.data(),
                        unsigned(mIndices.size()),&mView,&mProjection,mTransformsChanged);
    }
};
struct Scene {
    struct Manager final : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    struct Rules final : RRuleGameRules {
        EntityCategory projectiles;
        const EntityCategory& LookupCategory(const char* name) const override {
            if (!std::strcmp(name,"PROJECTILE")) return projectiles;
            return RRuleGameRules::LookupCategory(name);
        }
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext selection;
    UserOrderContext orders{driver,commands,selection};
    std::unique_ptr<RProjectileBlueprint> blueprints[Max];
    std::unique_ptr<RMeshBlueprint> meshes[Max];
    std::unique_ptr<UserFrameReceiver> frame;
    draw::Camera camera;
    Submission target;

    Scene() {
        orders.rules=&rules;
        frame=std::make_unique<UserFrameReceiver>(orders,256,256);
    }
    void Apply(const View& v) {
        SimFrame data;
        camera.size={v.width,v.height};
        camera.matrices.viewProjection=v.vp;
        camera.scaled=v.scaled;
        if (frame->Entries().empty()) {
            data.mNewArmies.resize(3);
            data.mResearchDefinitions.resize(3);
            for (U j=0;j<3;++j) data.mNewArmies[j].mIndex=j;
            for (U j=0;j<v.count;++j) {
                blueprints[j]=std::make_unique<RProjectileBlueprint>("projectile"+std::to_string(j),&rules);
                meshes[j]=std::make_unique<RMeshBlueprint>("mesh"+std::to_string(j),&rules);
                auto& c=data.mNewEntities.emplace_back();
                c.mEntity={v.objects[j].id};
                c.mBlueprint=blueprints[j].get();
            }
        }
        for (U j=0;j<v.count;++j) {
            const auto& e=v.objects[j];
            blueprints[j]->mStrategicIconName.Assign(Path(j,e.icon).c_str());
            meshes[j]->mIconFadeInZoom=e.fade;
            auto& update=data.mUpdates.mEntities.emplace_back();
            update.mId={e.id};
            auto& d=update.mData;
            d.mTransform28={{1,0,0,0},e.position};
            d.mTransform44={{1,0,0,0},e.previous};
            if (e.mesh) d.mMesh=meshes[j].get();
            d.mUnknown60=1;
            d.mUnknown115=e.dead;
        }
        frame->Apply(data);
    }
};
} // namespace projectileview
