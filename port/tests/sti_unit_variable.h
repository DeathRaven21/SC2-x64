#pragma once
#include "sti_unit_arrays.h"
#include "sti_unit_constant.h"
#include "stiunitvariable_fixture.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/STIUnitVariable.h"
#include "gpg/RSharedPointerType.h"

namespace unit64 {
using Variable=SSTIUnitVariableData;
using Pose=std::shared_ptr<CAniPose>;

inline unitvar::Fields FieldsOf(const Variable& v) {
    return {v.mUnknown00.value,v.mUnknown04,v.mUnknown18,v.mUnknown1C,v.mUnknown20,v.mJob,v.mUnknown2C,
            v.mUnknown3C,v.mMovement,v.mPathMove,v.mFlags68,v.mUnknown74.value};
}
inline void Local(Variable& v,U i) {
    for (U j=0;j<3;++j) {
        auto& list=v.mLocalIds[j];
        list.ResetStorage();
        for (U k=0;k<unitvar::ListCount(i,j);++k)
            AppendUnitId(list,{unitvar::ListValue(i,j,k)});
    }
}
inline Arrays View(Variable& v) { return {v.mWeapons,v.mAbilities,v.mUpgrades}; }

struct VariableSetup : ArraySetup {
    AttributesSetup attrs{*this};
    gpg::RType *type{},*shared{};
    std::array<Pose,3> samples;
    std::array<std::weak_ptr<CAniPose>,3> controls;

    VariableSetup() {
        STI_RegisterUnitVariable();
        STI_RegisterUnitVariable();
        gpg::SER_RunHelpers();
        type=attrs.CheckType<Variable>();
        shared=gpg::RTYPE_Of<Pose>();
        Check(shared && shared->mSize==sizeof(Pose) && shared->IsIndexed());
        Check(shared->IsIndexed()==shared->IsPointer());
        std::printf("%s %d\n",shared->GetName(),shared->mVersion);
        for (U j=1;j<=2;++j) {
            auto& p=samples[j];
            p=std::make_shared<CAniPose>();
            p->mScale=unitvar::Scale(j);
            p->mBoundingRadius=unitvar::Time(j);
        }
        Variable v;
        unitvar::Default(FieldsOf(v));
        for (const auto& p:v.mPoses) Check(!p);
        for (auto& list:v.mLocalIds) Check(!list.size() && list.capacity()==8);
        for (auto id:v.mUnknownD4) Check(id.value==0xf0000000u);
        for (const auto& value:v.mEconomy) Check(!value.mEnergy && !value.mMass && !value.mResearch);
        for (auto& s:v.mUnknown78) Check(s.empty());
        unitconstant::CheckDefaults(v.mAttributes.mValues);
    }

    void FillVariable(Variable& v,U i) {
        unitvar::Input s(i);
        auto& d=s.data;
        v.mUnknown00={d.id};
        v.mUnknown04=d.ints;
        v.mUnknown18=d.count;
        v.mUnknown1C=d.more;
        v.mUnknown20=d.wide;
        v.mJob=EJobType(d.job);
        v.mUnknown2C=d.values;
        v.mUnknown3C=d.groups;
        v.mMovement=ERuleBPUnitMovementType(d.movement);
        v.mPathMove=EPathMoveType(d.path);
        v.mFlags68=d.flags;
        v.mUnknown74={d.other};
        v.mUnknown78=s.strings;
        for (U j=0;j<3;++j) {
            auto& row=s.economy[j];
            v.mEconomy[j]={row[0],row[1],row[2]};
            v.mUnknownD4[j]={s.entities[j]};
        }
        for (U j=0;j<2;++j) v.mPoses[j]=samples[unitvar::PoseId(i,j)];
        Local(v,i);
        Set(View(v),i);
        attrs.Fill(v.mAttributes,i);
    }
    void VerifyPose(Pose& v,U id,bool loaded) {
        auto* index=shared->IsIndexed();
        Check(index->GetCount(&v)==int(bool(id)));
        auto ref=index->SubscriptIndex(&v,-3);
        Check(ref.mObj==v.get() && ref.mType==gpg::RTYPE_Of<CAniPose>());
        auto display=shared->GetLexical({&v,shared});
        if (!id) {
            Check(!v && display=="NULL");
            return;
        }
        Check(display.size()>2 && display.front()=='[' && display.back()==']');
        Check(v && v->mScale==unitvar::Scale(id) && v->mBoundingRadius==unitvar::Time(id));
        if (!loaded) Check(v==samples[id]);
        else {
            Check(v!=samples[id]);
            if (controls[id].expired()) controls[id]=v;
            Check(v==controls[id].lock());
            Check(!v.owner_before(controls[id]) && !controls[id].owner_before(v));
        }
    }
    void VerifyVariable(Variable& v,U i,bool loaded) {
        unitvar::Amounts economy{};
        unitvar::Entities entities{};
        for (U j=0;j<3;++j) {
            auto& e=v.mEconomy[j];
            economy[j]={e.mEnergy,e.mMass,e.mResearch};
            entities[j]=v.mUnknownD4[j].value;
        }
        unitvar::Verify(i,FieldsOf(v),economy,entities,v.mUnknown78,loaded);
        for (U j=0;j<2;++j) VerifyPose(v.mPoses[j],unitvar::PoseId(i,j),loaded);
        U local=loaded ? 13:i;
        for (U j=0;j<3;++j) {
            auto& list=v.mLocalIds[j];
            Check(list.size()==unitvar::ListCount(local,j));
            for (U k=0;k<list.size();++k) Check(list[k].value==unitvar::ListValue(local,j,k));
        }
        VerifyArrays(View(v),i);
        attrs.Verify(v.mAttributes,i);
    }
};
} // namespace unit64
