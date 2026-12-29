#include "../src/moho/BatchFactory.h"
#include "../src/moho/Camera.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/LuaObject.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/StrategicIconPass.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserFrame.h"
#include "iconpass_fixture.h"

namespace iconpass {
using namespace Moho;
struct Host final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override {
        unsigned char bytes[256]{};
        auto data=std::make_shared<SBatchTextureData>();
        if (!data->Assign(16,16,bytes,64)) std::abort();
        return data;
    }
};
struct Target final : draw::StrategicIconPassTarget,PrimitiveBatch {
    PrimitiveBatch& Queue() override { return *this; }
    void Submit() override { std::abort(); }
    void Select(const char* name) override { std::printf("%s ",name); }
    void Emit(const draw::StrategicIconView&,const draw::StrategicIcon& icon) override {
        ++count;
        Print(icon.entity.mId.value);
        Print(icon.position.x);Print(icon.position.y);Print(icon.position.z);
        for (auto& texture:{icon.base,icon.pause,icon.stunned}) {
            auto* file=dynamic_cast<CD3DFileBatchTexture*>(texture.get());
            Print(file?U(std::atoi(file->Name().c_str())):0u);
        }
        Print(U(icon.allied)|(U(icon.paused)<<8)|(U(icon.isStunned)<<16)|(U(icon.hideBase)<<24));
        Print(U(icon.faded));
    }
    unsigned count=0;
    void PrintResult() {
        std::printf("f ");
        Print(mView);Print(mProjection);
    }
};

struct Native {
    struct Manager final : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    struct Rules final : RRuleGameRules {
        EntityCategory carrier;
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        const EntityCategory& LookupCategory(const char* name) const override {
            if (std::string(name)=="CARRIER") return carrier;
            return RRuleGameRules::LookupCategory(name);
        }
    } rules;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext selection;
    UserOrderContext orders{driver,commands,selection};
    Host host;
    BatchTextureCache cache{&host};
    draw::StrategicIconState state{cache,LuaObject{}};
    std::shared_ptr<CD3DFileBatchTexture> files[17];
    std::unique_ptr<RUnitBlueprint> blueprints[Count];
    std::unique_ptr<RMeshBlueprint> meshes[Count];
    std::unique_ptr<UserFrameReceiver> frame;
    std::vector<UserEntity*> visible;
    gpg::Rect2i playable{area[0],area[1],area[2],area[3]};

    Native() {
        for (U i=1;i<=16;++i) files[i]=cache.File((std::to_string(i)+".dds").c_str(),0);
        for (U i=0;i<8;++i) state.icons.generic[i]=files[i+1];
        state.icons.pause=files[14];
        state.icons.stunned=files[15];
        state.icons.white=files[16];
        orders.rules=&rules;
        orders.playable=&playable;
        frame=std::make_unique<UserFrameReceiver>(orders,256,256);
    }
    void Check(const Sample& s) {
        SimFrame data;
        data.mFocusArmy=U(s.focusArmy);
        data.mTick=s.tick;
        if (visible.empty()) {
            data.mNewArmies.resize(3);
            data.mResearchDefinitions.resize(3);
            for (unsigned j=0;j<3;++j) data.mNewArmies[j].mIndex=j;
            for (unsigned j=0;j<Count;++j) {
                blueprints[j]=std::make_unique<RUnitBlueprint>("unit"+std::to_string(j),&rules);
                meshes[j]=std::make_unique<RMeshBlueprint>("mesh"+std::to_string(j),&rules);
                auto& c=s.entities[j].unit ? data.mNewUnits.emplace_back().mEntity
                                           : data.mNewEntities.emplace_back();
                c.mEntity={s.entities[j].id};
                c.mBlueprint=blueprints[j].get();
            }
            rules.carrier.Add(*blueprints[0]);
        }
        for (unsigned j=0;j<Count;++j) {
            auto& e=s.entities[j];
            auto& bp=*blueprints[j];
            bp.mStrategicIconName.Assign(e.hasIcon?"icon":"");
            bp.mStrategicIconSortPriority=std::uint8_t(e.priority);
            bp.mAir.mCanFly=e.fly;
            bp.mPhysics.mMotionType=e.mobile?ERuleBPUnitMovementType(1):RULEUMT_None;
            for (U k=0;k<4;++k) bp.mStrategicIcons[k]=(j==15 && s.tick%5==0)?nullptr:files[9+k];
            meshes[j]->mIconFadeInZoom=e.limit;
            meshes[j]->mShowIconInStrategicMode=e.draw;
            auto& update=data.mUpdates.mEntities.emplace_back();
            update.mId={e.id};
            auto& d=update.mData;
            d.mTransform28={{1,0,0,0},e.position};
            d.mTransform44={{1,0,0,0},e.previous};
            if (e.mesh) d.mMesh=meshes[j].get();
            d.mUnknown60=1;
            d.mUnknown114=e.building;
            d.mUnknown115=e.dead;
            d.mUnknown68={e.carrier?1u:0xf0000000u};
            d.mLayer=e.fly?LAYER_Air:LAYER_Land;
            if (e.custom) d.mStrategicIcon=files[13];
            if (!e.unit) continue;
            auto& unit=data.mUpdates.mUnits.emplace_back();
            unit.mId={e.id};
            unit.mData.mUnknown04[2]=e.stunned;
            unit.mData.mUnknown1C=int(e.disabled);
            unit.mData.mFlags68[2]=e.attached;
            unit.mData.mFlags68[3]=e.paused;
            unit.mData.mAttributes.mToggleCaps=ERuleBPUnitToggleCaps(e.toggles);
            unit.mUnknown458=e.flags;
        }
        frame->Apply(data);
        if (visible.empty()) {
            for (unsigned j=0;j<3;++j) for (unsigned k=0;k<3;++k)
                if (s.allies[j]&(1u<<k)) frame->Player().Army(j)->mVariable.mSets[ALLIANCE_Ally].Add(k);
            for (auto& e:s.entities) visible.push_back(frame->Entries().at(e.id).object.get());
            visible.push_back(nullptr);
        }
        selection.selected.clear();
        unsigned slot=0;
        for (auto& e:s.entities) if (e.selected)
            selection.selected[slot++].Set(frame->FindUnit({e.id}));
        orders.cursorTarget.Set(visible[s.hover]);
        draw::Camera camera;
        camera.scaled=s.scaled;
        camera.size={s.width,s.height};
        draw::StrategicIconFrame view{camera,s.focus,U(s.viewer),s.fraction,false,s.zoom,s.maximum,{}};
        draw::StrategicIconSettings settings{s.enabled,s.nis,s.always,s.zoomTest};
        settings.zoomDistance=s.zoomCutoff;
        Target target;
        auto count=draw::DrawStrategicIcons(target,state,*frame,orders,view,visible,settings);
        if (count!=target.count) std::abort();
        for (auto& layer:state.layers) if (!layer.empty()) std::abort();
        target.PrintResult();
    }
};
} // namespace iconpass

int main(int argc,char** argv) {
    Moho::BATCHTEXTURE_RegisterReflection();
    iconpass::Native native;
    return iconpass::Run(argc,argv,[&](const auto& s){ native.Check(s); });
}
