#pragma once
#include "conditionitem_fixture.h"
#include "../src/moho/AiConditionItemArchive.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace conditionitem {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;

struct Catalog : ISpec {
    int NextBlueprintOrdinal() override { return 17; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    RAiSkirmishItemBlueprint bp{"test",this};
    void Bind(BinaryWriteArchive& a) { a.PreRegisterOwned(REF_MakeDynamic(&bp)); }
    void Bind(BinaryReadArchive& a) { a.PreRegister(REF_MakeDynamic(&bp)); }
    void Fill(AiConditionItem& item,Entry d) {
        item.mType=ESkirmishConditionType(d.Type());
        item.mResult=d.Result();
        item.mBase=d.Text(1);
        item.mItem=d.Linked()?&bp:nullptr;
        item.mOnDemand=d.Demand();
        auto& r=item.mSpec;
        r.mConditionType=ESkirmishConditionType(d.Rule());
        r.mConditionStringOne=d.Text(2);
        r.mConditionStringTwo=d.Text(3);
        r.mConditionIntegerOne=-int(d.i*17);
        r.mConditionIntegerTwo=int(d.i*3);
        r.mConditionFloat=float(d.i)/8;
        r.mConditionBool=d.i&2;
        r.mConditionCategoryStringOne=d.Text(4);
        r.mConditionCategoryStringTwo=d.Text(5);
        r.mConditionCategoryOne.mSet.Add(d.Ordinal());
        r.mConditionCategoryTwo.mSet.Add(d.Ordinal()+101);
    }
    void Check(AiConditionItem& item,Entry d) {
        auto ref=item.GetDerivedObjectRef();
        Require(ref.mObj==&item && ref.mType==RTYPE_Of<AiConditionItem>());
        Require(item.GetType()==d.Type() && item.mResult==d.Result() && item.mOnDemand==d.Demand());
        Require(item.mBase==d.Text(1) && item.mItem==(d.Linked()?&bp:nullptr));
        auto& r=item.mSpec;
        Require(r.mConditionType==d.Rule());
        Require(r.mConditionStringOne==d.Text(2) && r.mConditionStringTwo==d.Text(3));
        Require(r.mConditionIntegerOne==-int(d.i*17) && r.mConditionIntegerTwo==int(d.i*3));
        Require(r.mConditionFloat==float(d.i)/8 && r.mConditionBool==bool(d.i&2));
        Require(r.mConditionCategoryStringOne==d.Text(4) && r.mConditionCategoryStringTwo==d.Text(5));
        Require(r.mConditionCategoryOne.mSet.Contains(d.Ordinal()));
        Require(r.mConditionCategoryTwo.mSet.Contains(d.Ordinal()+101));
    }
};
} // namespace conditionitem
