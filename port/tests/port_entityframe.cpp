#include "entityframe_fixture.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/Entity.h"
#include "../src/moho/SimArmy.h"

namespace entityframe {
using namespace Moho;
struct Native {
    Sim sim;
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    Entity parent,children[6],actor{&sim};
    SimFrame frame;
    Native() {
        parent.mConstant.mEntity={0x300007};
        for (U i=0;i<6;++i) children[i].mConstant.mEntity={0x400001+i};
        army.mConstant.mIndex=0;
        sim.mFocusArmy=0;
    }
    void Add(Step s,bool last) {
        actor.mArmy=s.Flag(0)?&army:nullptr;
        actor.mUnknown238=actor.mUnknown244=int(s.mode);
        actor.mUnknown1A0=s.Flag(1);
        actor.mUnknown1A2=last || s.Flag(2);
        actor.mConstant.mEntity={s.id};
        actor.mConstant.mUnknown08=s.value;
        actor.mConstant.mUnknown0C=s.Flag(3);
        actor.mParent.Set(s.Flag(4)?&parent:nullptr);
        auto& childrenOut=actor.mAttachedEntities;
        childrenOut.clear();
        for (U i=0;i<s.count;++i) {
            auto id=s.Child(i);
            childrenOut.emplace_back(id==invalid?nullptr:&children[id-0x400001]);
        }
        auto& v=actor.mVariable;
        v.mUnknown116=s.Flag(5);v.mUnknown11A=s.Flag(6);v.mUnknown115=s.Flag(7);
        v.mUnknown110=int(s.value);
        actor.mDirty.MoveToTailOf(&sim.mDirty);
        PublishEntity(frame,actor);
        Show(v.mVisibility);
        Show(v.mUnknown118+2*actor.mUnknown1A3+4*!sim.mDirty.Empty()+8*v.mUnknown116+16*v.mUnknown11A);
        Show(v.mUnknown68.value);Show(U(v.mAttachments.size()));
    }
    void Output() {
        Show(U(frame.mNewEntities.size()));
        for (auto& e:frame.mNewEntities) {
            Show(e.mEntity.value);Show(e.mUnknown08);Show(e.mUnknown0C);
        }
        Show(U(frame.mHiddenEntities.size()));
        for (auto e:frame.mHiddenEntities) Show(e.value);
        Show(U(frame.mUpdates.mEntities.size()));
        for (auto& e:frame.mUpdates.mEntities) {
            auto& v=e.mData;
            Show(e.mId.value);Show(v.mUnknown68.value);Show(v.mVisibility);Show(v.mUnknown110);
            Show(v.mUnknown115+2*v.mUnknown116+4*v.mUnknown118+8*v.mUnknown11A);
            Show(U(v.mAttachments.size()));
            for (const auto& c:v.mAttachments) Show(c.mEntity.value);
        }
    }
};
} // namespace entityframe
int main(int argc,char** argv) { return entityframe::Cases<entityframe::Native>(argc,argv); }
