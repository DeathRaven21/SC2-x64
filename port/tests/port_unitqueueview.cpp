#include "userqueries_native.h"
#include "unitqueueview_fixture.h"

namespace worldselect {
struct QueueView : QueryHost {
    using QueryHost::QueryHost;
    void Run(QueueViewCase p) {
        Begin(p);
        for (auto& unit:units) {
            unit.mQueue.reset();
            unit.mFactoryQueue.reset();
        }
        Apply(p.plan);
        for (U j=0;j<3;++j) {
            units[j].mAttachedTo={p.Parent(j)};
            if (p.Member(j)) commands[1]->AddUnit(3,units[j]);
        }
        if (p.i&16) {
            UserCommandTarget target;
            target.type=STITARGET_Entity;
            target.entity.Set(units+1);
            commands[1]->SetTarget(4,target);
        }
        Script(queueViewScript);
        if (units[0].mQueue) units[0].mQueue->Clear(5);
        if (units[0].mFactoryQueue) units[0].mFactoryQueue->Clear(5);
        Script(queueViewScript);
        auto* previous=commands[0]->mWeakHead;
        std::unique_ptr<UserCommandQueue> queue;
        if (p.i&1) {
            queue=std::make_unique<UserCommandQueue>(units[0],db);
            queue->Add(*commands[0],6);
            VerifyInput(queue->First()==commands[0]);
            VerifyInput(commands[0]->mWeakHead!=previous);
        }
        queue.reset();
        VerifyInput(commands[0]->mWeakHead==previous);
        End();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::records,[](auto rules,unsigned n) {
        worldselect::Data grids;
        for (unsigned i=0;i<n;++i) worldselect::QueueView(grids,rules).Run(worldselect::QueueViewCase(i));
    });
}
