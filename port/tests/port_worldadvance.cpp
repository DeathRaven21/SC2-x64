#include "worldidle_native.h"
#include "worldadvance_fixture.h"

namespace worldselect {
struct AdvanceTest : IdleTest {
    using IdleTest::IdleTest;
    VisionDB visibility{256,256};
    void Begin(const AdvancePlan& p) {
        army.mVariable.mSets[ALLIANCE_Ally].Add(0);
        army.mVariable.mSets[ALLIANCE_Ally].Add(2);
        for (U j=0;j<3;++j) units[j].InitializeQueues(db,*orders.rules,p.Owner(j)?&army:nullptr);
        army.AddQuickSelect(nullptr);
        UserUnit expired;
        expired.mBlueprint=units[0].mBlueprint;
        army.AddQuickSelect(&expired);
        for (U j:{2,0,1,0,2,1}) army.AddQuickSelect(&units[j]);
    }
    void Step(const AdvancePlan& p,U frame) {
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            if (frame==1) {
                u.mQueue->Add(*commands[0],12+j);
                if (u.mFactoryQueue) u.mFactoryQueue->Add(*commands[1],14);
                if (u.mAlternateQueue) u.mAlternateQueue->Add(*commands[2],13);
            }
            if (frame==2 && j==2) u.mQueue->Clear(15);
            u.mBeingBuilt=p.Built(j,frame);
            u.mDead=p.Dead(j,frame);
            u.mUnitVariable.mFlags68[2]=p.Busy(j,frame);
            u.mUnitVariable.mUnknown20=p.CanRevive(j,frame) ? 1ll<<UNITSTATE_Resurrectable : 0;
            u.mEntityAttributes.mWords[0]=p.Radius(j,frame);
            u.mUnitConstant.mUnknown0C=p.Hidden(j,frame);
            u.mVisionFrom={p.X(j,frame)-2,4,p.Z(j,frame)-3};
            u.mPosition={p.X(j,frame),9,p.Z(j,frame)};
            u.Advance(10+frame,p.Owner(j)?&army:nullptr,p.Vision(frame)?&visibility:nullptr,p.Focus(frame));
            Show(u.mIdle); Show(u.mQueue->Commands().size());
            for (auto* q:{u.mFactoryQueue.get(),u.mAlternateQueue.get()}) Show(q?U(q->Commands().size()):9u);
            Show(bool(u.mVision));
            if (u.mVision) {
                const auto& n=*u.mVision->Get();
                Show(n.allied); floats::Print(n.from); floats::Print(n.to);
            }
        }
        gpg::fastvector_n<VisionDB::Circle,2> output;
        visibility.Collect(output,.375f);
        Show(output.size());
        for (const auto& c:output) floats::Print(c);
        if (frame==2) army.RemoveQuickSelect(nullptr);
        if (frame==3) army.RemoveQuickSelect(&units[2]);
    }
    void Quick() {
        auto copy=army.GetQuickSelect();
        Show(copy.size());
        for (auto& ref:copy) Show(ref.Get()?ref.Get()->mId.value:0u);
    }
    void End() {
        UserSelection groups[]{army.GetIdleEngineers(),army.GetIdleFactories(),army.GetIdleExperimentals()};
        for (auto& group:groups) {
            for (U j:{2,1,0,2}) {
                auto range=group.equal_range(&units[j]);
                Show(range.first!=range.second);
                Show(U(group.erase(&units[j])));
            }
            VerifyInput(group.empty());
        }
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::UserArmy::QuickSelectList list;
    Moho::ScopedWeakPtr<Moho::UserUnit> empty;
    try { Moho::InsertWeak(list,0,0x20000000u,empty); }
    catch (const std::length_error& e) {
        if (std::string(e.what())=="vector<T> too long" && list.empty())
            return RunIdle(argc,argv,worldselect::advanceUnits,[](auto rules,unsigned n) {
                worldselect::AdvanceTests<worldselect::AdvanceTest>(rules,n);
            });
    }
    return 3;
}
