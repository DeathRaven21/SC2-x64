#include "unitowners_fixture.h"
#include "../src/moho/AniActor.h"
#include "../src/moho/CommandInteract.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/InstanceCounter.h"
#include "../src/moho/RaisedPlatform.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitAnimation.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/UnitMotion.h"

namespace unitowners {
using namespace Moho;
struct Native {
    struct PlatformEntry final : NavigationAgent {
        NavigationLink link{this};
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override {}
        ~PlatformEntry() override { link.Unlink(); }
    };
    void Components(Plan d) {
        static InstanceCounter counter{"class Moho::Unit"};
        Value(counter.Update(1));
        CEconomy economy;
        Unit unit;
        auto& state=unit.EnsureLifecycle();
        if (d.Present(0)) {
            state.mUnitMotion=std::make_unique<CUnitMotion>();
            if (d.Present(1)) state.mUnitMotion->mRequest=std::make_unique<CEconRequest>(economy,SEconValue{});
        }
        Value(economy.mRequests.Empty());
        state.mUnitMotion.reset();
        Check(economy.mRequests.Empty());
        if (d.Present(2)) state.mCommandQueue=std::make_unique<CUnitCommandQueue>();
        if (d.Present(3)) state.mAlternateQueue=std::make_unique<CUnitCommandQueue>();
        if (d.Present(4)) state.mCommandIL=std::make_unique<CUnitCommandIL>();
        UnitLifecycle::ReleaseComponents(unit,&state,true);
        Check(!state.mCommandQueue && !state.mAlternateQueue && !state.mCommandIL);
        gpg::DListNode platform;
        auto data=std::make_unique<RaisedPlatformData>();
        if (d.Present(5)) {
            auto entry=std::make_unique<PlatformEntry>();
            entry->link.MoveToTailOf(&platform);
            data->entry=std::move(entry);
        }
        Value(platform.Empty());
        data.reset();
        Check(platform.Empty());
        if (d.Present(6)) unit.mRaisedPlatformData=std::make_unique<RaisedPlatformData>();
        unit.mRaisedPlatformData.reset();
        if (d.Present(7)) unit.mActor=std::make_unique<CAniActor>();
        unit.mActor.reset();
        state.mAnimation=std::make_unique<UnitAnimationState>();
        if (d.Present(8)) state.mAnimation->map=std::make_unique<UnitAnimationMap>();
        if (d.Present(9)) state.mAnimation->costumes=std::make_unique<UnitCostumes>(unit);
        state.mAnimation.reset();
        if (d.Present(10)) state.mVendor=std::make_unique<UnitVendor>();
        state.mVendor.reset();
        Value(counter.Update(-1));
    }
    struct Interface { virtual ~Interface()=default; };
    using Owner=std::unique_ptr<Interface>;
    struct Probe final : Interface {
        U id;
        Owner& slot;
        Probe(U n,Owner& owner) : id(n),slot(owner) {}
        ~Probe() override {
            Value(id);
            if (id==4) Value(slot.get()!=this);
        }
    };
    void VirtualOwners(Plan d) {
        Owner slot;
        for (U j=0;j<10;++j) {
            if (d.Present(j+11)) slot=std::make_unique<Probe>(j+10,slot);
            Check(bool(slot.get())==d.Present(j+11));
            slot.reset();
        }
        if (d.Present(21)) slot=std::make_unique<Probe>(4,slot);
        slot.reset(d.Present(22)?new Probe(5,slot):nullptr);
        Check(bool(slot)==d.Present(22));
    }
    void Links(Plan d) {
        gpg::DListNode a,b,nodes[3];
        for (auto& node:nodes) node.MoveToTailOf(&a);
        for (U j=0;j<3;++j) if (d.Present(j+24)) nodes[j].MoveToTailOf(&b);
        for (auto* head:{&a,&b}) {
            U n=0;
            for (auto* p=head->mNext;p!=head;p=p->mNext) {
                Check(++n<=3 && p->mNext->mPrev==p);
                Value(U(p-nodes)+1);
            }
            Value(0);
        }
        for (auto& node:nodes) { node.Unlink();Check(node.Empty()); }
        Check(a.Empty() && b.Empty());
    }
};
} // namespace unitowners
int main(int argc,char** argv) { return unitowners::Run<unitowners::Native>(argc,argv); }
