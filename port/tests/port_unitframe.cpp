#include "unitframe_fixture.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/Unit.h"

namespace unitframe {
using namespace Moho;
struct Native {
    Sim sim;
    CUnitCommand commands[8];
    CUnitCommandQueue queues[2];
    CAiBuilderImpl builder;
    Unit owner{&sim};
    SimFrame frame;
    ~Native() {
        owner.mCommandQueue=owner.mAlternateQueue=nullptr;
        owner.mBuilder=nullptr;
        for (auto& queue:queues) queue.mCommands.clear();
        builder.Commands().clear();
    }
    void Trace(const SSTIUnitVariableData& v) {
        for (U k:{4,9,10}) Show(v.mFlags68[k]);
        for (auto& list:v.mLocalIds) {
            Show(U(list.size()));Show(U(list.capacity()));
            for (auto id:list) Show(id.value);
        }
    }
    void Play(Trial q) {
        auto& unit=owner.mUnitVariable;
        owner.mConstant.mEntity={q.Word(0)};
        owner.mUnknown1A2=q.Flag(0);owner.mUnknown1A3=q.Flag(1);
        owner.mUnitConstant.mUnknown0C=q.Flag(11);
        for (U j=0;j<3;++j) owner.mUnitConstant.mValues[j]=floats::FromBits(q.Word(110+j));
        for (U k:{4,9,10}) unit.mFlags68[k]=q.Flag(k+12);
        for (U k=0;k<8;++k) commands[k].mConstant.mId=int(q.Word(10+k));
        for (U j=0;j<3;++j) {
            for (U k=0;k<q.Cached(j);++k) AppendUnitId(unit.mLocalIds[j],{q.Word(50+j*17+k)});
            auto& list=j<2?queues[j].mCommands:builder.Commands();
            for (U k=0;k<q.Count(j);++k) {
                int pick=q.Pick(j,k);
                list.emplace_back(pick>=0?&commands[pick]:nullptr);
            }
            if (j<2) queues[j].mDirty=q.Dirty(j);
            else builder.SetDirty(q.Dirty(j));
        }
        owner.mCommandQueue=q.Present(0)?queues:nullptr;
        owner.mAlternateQueue=q.Present(1)?queues+1:nullptr;
        owner.mBuilder=q.Present(2)?&builder:nullptr;
        for (U pass=0;pass<2;++pass) {
            if (pass) owner.mUnknown1A2=false;
            PublishEntity(frame,owner);
            Show(owner.mUnknown1A3);
            for (auto& queue:queues) Show(queue.Dirty());
            Show(builder.Dirty());
            Trace(unit);
        }
        Show(U(frame.mNewEntities.size()));Show(U(frame.mNewUnits.size()));
        for (auto& item:frame.mNewUnits) {
            Show(item.mEntity.mEntity.value);Show(item.mUnit.mUnknown0C);
            for (float x:item.mUnit.mValues) Show(Bits(x));
        }
        Show(U(frame.mHiddenEntities.size()));
        Show(U(frame.mUpdates.mUnits.size()));
        for (auto& item:frame.mUpdates.mUnits) {
            Show(item.mId.value);Show(item.mUnknown458);Trace(item.mData);
        }
        Show(U(frame.mUpdates.mEntities.size()));
        for (auto& item:frame.mUpdates.mEntities) Show(item.mId.value);
    }
};
} // namespace unitframe
int main(int argc,char** argv) { return unitframe::Cases<unitframe::Native>(argc,argv); }
