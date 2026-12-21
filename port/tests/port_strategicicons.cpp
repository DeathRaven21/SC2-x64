#include "../src/moho/StrategicIcons.h"
#include "../src/moho/BatchFactory.h"
#include "../src/moho/Camera.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserUnit.h"
#include "../src/moho/UserResearch.h"
#include "strategicicons_fixture.h"
#include <cstring>

namespace icons {
using namespace Moho;
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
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
struct Target final : draw::StrategicIconTarget {
    struct Batch final : PrimitiveBatch { void Submit() override { std::abort(); } } batch;
    static U Index(const draw::IconTexture& texture) { return texture->width-13; }
    void BindIcon(const draw::IconTexture& texture) override { Print(Index(texture)); }
    PrimitiveBatch& IconBatch() override { return batch; }
};
struct Native {
    Host host;
    BatchTextureCache cache{&host};
    Rules rules;
    RUnitBlueprint bp{"test",&rules};
    UserArmy armies[4];
    draw::StrategicIconSet set;
    draw::IconTexture custom;
    Native() {
        for (U i=0;i<4;++i) {
            armies[i].mConstant.mIndex=i;
            armies[i].mVariable.mArmyColor=armyColor[i];
        }
        armies[0].mVariable.mSets[ALLIANCE_Ally].Add(2);
        armies[0].mVariable.mSets[ALLIANCE_Enemy].Add(1);
        for (U i=1;i<=16;++i) {
            auto texture=cache.File(("icon"+std::to_string(i)+".dds").c_str(),0);
            texture->width=width(i);
            texture->height=height(i);
            if (i<=8) set.generic[i-1]=texture;
            else if (i<=12) bp.mStrategicIcons[i-9]=texture;
            else if (i==13) custom=texture;
            else if (i==14) set.pause=texture;
            else if (i==15) set.stunned=texture;
            else set.white=texture;
        }
    }
    void Check(const Sample& t) {
        UserEntity plain;
        UserUnit unit;
        auto& entity=t.unit?static_cast<UserEntity&>(unit):plain;
        entity.mBlueprint=&bp;
        entity.mLayer=ELayer(t.layer);
        unit.mFlags698=t.flags;
        bp.mPhysics.mMotionType=t.mobile?ERuleBPUnitMovementType(1):RULEUMT_None;
        Print(Target::Index(draw::GenericIcon(set,entity,bp,t.hovered)));
        const bool eligible=!t.unit || (t.flags&8);
        auto base=draw::SelectIcon(set,entity,bp,eligible,t.hovered,t.selected);
        Print(Target::Index(base));
        draw::Camera camera;
        camera.size={t.viewport[0],t.viewport[1]};
        std::memcpy(camera.matrices.viewProjection.row,t.matrix,64);
        draw::StrategicIconView view{camera,t.viewer?armies:nullptr,
            {palette[0],{palette[1],palette[2],palette[3]},palette[4]},
            t.tick,t.fraction,t.scale,t.blink,t.duration,t.teamColors};
        draw::StrategicIcon icon{entity,armies[t.owner],t.position,base,
            t.pauseTexture?set.pause:nullptr,t.stunTexture?set.stunned:nullptr,
            t.overlay?custom:nullptr,t.damage,t.allied,t.paused,t.stunned,t.hideBase,t.faded};
        Target target;
        draw::EmitStrategicIcon(target,view,icon);
        auto& batch=target.batch;
        lifebars::Result(0,0,batch.Topology(),batch.Vertices().data(),U(batch.Vertices().size()),
                         batch.Indices().data(),U(batch.Indices().size()));
    }
};
} // namespace icons
int main(int argc,char** argv) {
    Moho::BATCHTEXTURE_RegisterReflection();
    icons::Native native;
    return icons::Run(argc,argv,[&](const icons::Sample& t){ native.Check(t); });
}
