#include "../src/moho/UserBounds.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/GameRules.h"
#include "userbounds_fixture.h"

using namespace Moho;
using floats::Print;
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};

static void Check(const picking::Sample& t) {
    Rules rules;
    RUnitBlueprint bp("test",&rules);
    bp.mDisplay.mUniformScale=t.scale.z;
    bp.mSelectionSizeX=9;
    bp.mSelectionSizeY=7;
    bp.mSelectionSizeZ=8;
    bp.mSelectionCenterOffsetX=-4;
    bp.mSelectionCenterOffsetY=12;
    bp.mSelectionCenterOffsetZ=-11;
    bp.mSelectionMeshScaleX=t.size.x;
    bp.mSelectionMeshScaleY=t.size.y;
    bp.mSelectionMeshScaleZ=t.size.z;
    bp.mSelectionMeshOffsetX=t.offset.x;
    bp.mSelectionMeshOffsetY=t.offset.y;
    bp.mSelectionMeshOffsetZ=t.offset.z;
    SSTIEntityVariableData data;
    auto convert=[](picking::Pose p) { return VTransform{{p.w,p.x,p.y,p.z},p.p}; };
    data.mTransform28=convert(t.current);
    data.mTransform44=convert(t.previous);
    data.mUnknown0C=t.scale;
    data.mUnknown60=t.rate;
    UserBounds bounds;
    bounds.SetScale(data,t.blueprint && (t.mode&1)?&bp:nullptr);
    Print(bounds.Scale());
    auto* mesh=t.mode>2?&t.mesh:nullptr;
    Print(bounds.Model(data,t.fraction,mesh));
    Print(bounds.Fraction());
    auto box=bounds.Selection(data,t.fraction,mesh,t.blueprint?&bp:nullptr);
    Print(box);
    Print(draw::Enclose(box));
    for (float f:{t.fraction,.5f,bounds.Fraction(),1.f}) {
        Print(bounds.Interpolate(data,f));
        Print(bounds.Fraction());
    }
}

int main(int argc,char** argv) {
    return picking::Run(argc,argv,Check);
}
