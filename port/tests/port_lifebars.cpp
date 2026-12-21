#include "../src/moho/LifeBars.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UserUnit.h"
#include "lifebars_fixture.h"
#include <cstring>

namespace lifebars {
using namespace Moho;
struct Batch final : PrimitiveBatch {
    void Submit() override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};

static void Check(const Sample& t) {
    Rules rules;
    RUnitBlueprint bp("test",&rules);
    bp.mLifeBarSize=t.width;
    bp.mLifeBarHeight=t.height;
    bp.mLifeBarOffset=t.offset;
    UserEntity plain;
    UserUnit unit;
    unit.mUnitVariable.mUnknown2C=t.gauges;
    UserEntity& entity=t.unit ? static_cast<UserEntity&>(unit) : plain;
    entity.mBlueprint=&bp;
    entity.mHealth=t.health;
    entity.mMaxHealth=t.maximum;
    draw::Camera camera;
    camera.size={t.viewport[0],t.viewport[1]};
    camera.pixel=t.pixel;
    std::memcpy(camera.matrices.view.row,t.view,64);
    std::memcpy(camera.matrices.projection.row,t.projection,64);
    Batch batch;
    auto out=draw::EmitLifeBars(batch,camera,{},entity,t.position,t.tick,t.fraction);
    Result(out.x,out.y,batch.Topology(),batch.Vertices().data(),U(batch.Vertices().size()),
           batch.Indices().data(),U(batch.Indices().size()));
}
} // namespace lifebars

int main(int argc,char** argv) {
    return lifebars::Run(argc,argv,lifebars::Check);
}
