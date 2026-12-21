#pragma once
#include "platoonser_fixture.h"
#include "rootplan_native.h"
#include "squadser_native.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/ArmyImpl.h"

namespace platoonser {
using namespace gpg;
using namespace Moho;

struct References {
    squadser::References refs;
    rootplan::Context context;
    AiSkirmishBase base;
    AiSkirmishItem item;

    template<class Archive> void BindAll(Archive& a,CArmyImpl& army,CTaskStage& stage) {
        refs.Bind(a);
        context.BindContext(a,stage);
        rootplan::Context::Bind(a,&base);
        rootplan::Context::Bind(a,&item);
        rootplan::Context::Bind(a,&army);
    }
    using Groups=std::vector<std::unique_ptr<CPlatoon>>;
    static CPlatoon& Add(CArmyImpl& army,Groups& owners) {
        auto& p=owners.emplace_back(std::make_unique<CPlatoon>());
        army.mPlatoons.push_back(p.get());
        return *p;
    }
    void Fill(CPlatoon& p,CArmyImpl& army,CTaskStage& stage,const Sample& d) {
        p.mSim=&refs.sim;
        p.mArmy=&army;
        refs.Populate(p,{d.i});
        p.mTemplateName=d.Text(0);
        p.mAI=d.Text(1);
        p.mUniqueName=d.Text(2);
        p.mTextBC=d.Text(3);
        p.mTextD8=d.Text(4);
        p.mText134=d.Text(5);
        p.mItem=d.Item()?&item:nullptr;
        p.mSkirmishBase=d.Base()?&base:nullptr;
        p.mValue104=int(d.Value(1));
        p.mValue108=int(d.Value(2));
        p.mValue10C=d.Scale(1);
        p.mValue110=d.Scale(2);
        p.mValueF4=int(d.Movement());
        p.mFlag12C=d.Flag(0);
        p.mFlag12D=d.Flag(1);
        p.mFlag12F=d.Flag(2);
        p.mFlag131=d.Flag(3);
        p.mFlag132=d.Flag(4);
        p.mFlag12E=p.mFlag130=true;
        if (d.Root()) {
            p.mController=std::make_unique<RootPlatoonTask>();
            context.Fill(*p.mController,stage,&p,&refs.sim,{d.i});
        }
    }
    void Verify(CPlatoon& p,CArmyImpl& army,CTaskStage& stage,const Sample& d) {
        Require(p.mSim==&refs.sim && p.mArmy==&army);
        refs.Verify(p,{d.i});
        Require(p.mTemplateName==d.Text(0) && p.mAI==d.Text(1) && p.mUniqueName==d.Text(2));
        Require(p.mTextBC==d.Text(3) && p.mTextD8==d.Text(4) && p.mText134==d.Text(5));
        Require(p.mItem==(d.Item()?&item:nullptr) && p.mSkirmishBase==(d.Base()?&base:nullptr));
        Require(U(p.mValue104)==d.Value(1) && U(p.mValue108)==d.Value(2));
        Require(p.mValue10C==d.Scale(1) && p.mValue110==d.Scale(2));
        Require(U(p.mValueF4)==d.Movement());
        Require(p.mFlag12C==d.Flag(0) && p.mFlag12D==d.Flag(1) && p.mFlag12F==d.Flag(2));
        Require(p.mFlag131==d.Flag(3) && p.mFlag132==d.Flag(4));
        Require(!p.mFlag12E && !p.mFlag130);
        Require(bool(p.mController)==d.Root());
        if (p.mController) context.Verify(*p.mController,stage,&p,&refs.sim,{d.i});
    }
};
} // namespace platoonser