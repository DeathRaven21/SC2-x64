#include "bar_font_native.h"
#include "../src/moho/CountedObject.h"
#include "../src/moho/UserUnit.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UnitBlueprint.h"

namespace barlabels {
using namespace Moho;
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
static void TestOwner() {
    struct Face final : CountedObject {
        int& deletions;
        explicit Face(int& n):deletions(n) {}
        ~Face() override { ++deletions; }
    };
    int deletions=0;
    CountedPtr<Face> owner;
    owner.reset();
    owner.reset(new Face(deletions));
    CountedPtr<Face> retained=owner;
    owner.reset();
    if (owner || retained->mRefCount!=1 || deletions) std::abort();
    retained.reset();
    if (retained || deletions!=1) std::abort();
}

static void Check(const Sample& s) {
    Rules rules;
    RUnitBlueprint bp("unit",&rules);
    bp.mLifeBarOffset=s.offset;
    UserUnit unit;
    unit.mBlueprint=&bp;
    unit.mUnitVariable.mUnknown78={s.primary,s.secondary};
    for (U i=0;i<s.groupCount;++i) unit.mSelectionSets.emplace(keys[i]);
    draw::Camera camera;
    camera.matrices.viewProjection={{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
    camera.size={1280,720};
    draw::LifeBarSettings settings;
    settings.names=s.custom;
    settings.groups=s.groups;
    settings.fontSize=s.fontSize;
    settings.fontFace=s.face;
    settings.nameColor=s.customColor;
    settings.groupColor=s.groupColor;
    settings.style.offset=s.extra;
    FontTarget font;
    draw::LifeBarLabel label{font,settings,camera,unit,s.position,s.hide};
    draw::Point2 anchor{s.anchor[0],s.anchor[1]};
    auto name=label.CustomName(anchor);
    Print(name.x);Print(name.y);
    auto group=label.GroupNames(draw::HasLabelPoint(name)?name:anchor);
    Print(group.x);Print(group.y);
}
} // namespace barlabels

int main(int argc,char** argv) {
    barlabels::TestOwner();
    return barlabels::Run(argc,argv,barlabels::Check);
}
