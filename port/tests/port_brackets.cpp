#include "../src/moho/Camera.h"
#include "../src/moho/SelectionBrackets.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/GameRules.h"
#include "brackets_fixture.h"

namespace brackets {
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
    bp.mSelectionSizeX=t.dimensions.x;
    bp.mSelectionSizeY=t.dimensions.y;
    bp.mSelectionSizeZ=t.dimensions.z;
    bp.mSelectionCenterOffsetX=t.offset.x;
    bp.mSelectionCenterOffsetY=t.offset.y;
    bp.mSelectionCenterOffsetZ=t.offset.z;
    bp.mSelectionThickness=t.thickness;
    auto pose=[](Pose p) { return VTransform{{p.w,p.x,p.y,p.z},p.p}; };
    SSTIEntityVariableData data;
    data.mTransform28=pose(t.current);
    data.mTransform44=pose(t.previous);
    data.mUnknown0C=t.scale;
    data.mUnknown60=t.rate;
    UserBounds bounds;
    bounds.SetScale(data,nullptr);
    draw::Camera camera;
    camera.pixel=t.pixel;
    draw::RenderSelectParams params{t.fudge,t.lift,t.global,t.color,t.pixels,t.size,t.circular,t.turn};
    Batch batch;
    draw::EmitSelectionBrackets(batch,camera,params,{bounds,data,t.mesh,bp,t.unit},t.fraction,t.highlight);
    Result(batch.Topology(),batch.Vertices().data(),U(batch.Vertices().size()),batch.Indices().data(),
           U(batch.Indices().size()),bounds.Fraction());
}
} // namespace brackets

int main(int argc,char** argv) {
    return brackets::Run(argc,argv,brackets::Check);
}