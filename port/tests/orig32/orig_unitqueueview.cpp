#include "user_queries.h"
#include "../unitqueueview_fixture.h"

namespace worldselect {
struct QueueView : QueryHost {
    using QueryHost::QueryHost;
    void Run(QueueViewCase p) {
        Begin(p);
        Apply(p.plan);
        for (U j=0;j<3;++j) {
            units[j].data[0xb0/4]=p.Parent(j);
            if (p.Member(j)) Call(0xaa7030,{0,0,0,0,0,commands[1]},{3,units[j].Address()});
        }
        if (p.i&16) {
            U target[6]{};
            Call(0xa239b0,{P(target),units[1].Address()});
            Call(0xaa72e0,{},{commands[1],4,P(target)});
            Call(0x659980,{0,P(target)});
        }
        Script(queueViewScript);
        q[0].Clear(5);
        if (p.plan.units[0].factory) f[0].Clear(5);
        Script(queueViewScript);
        // The constructor unwind path releases either partially allocated queue.
        U queue=0,previous=Word(commands[0]);
        if (p.i&1) {
            queue=Call(0xefe00e,{},{0x70});
            VerifyInput(Call(0xaa9550,{},{queue,units[0].Address()})==queue);
            Call(0xaa97d0,{commands[0]},{queue,6,~0u});
            VerifyInput(Call(0xaa9d00,{queue})==commands[0]);
            VerifyInput(Word(commands[0])!=previous);
        }
        Call(0xabdbf0,{P(&queue)});
        VerifyInput(Word(commands[0])==previous);
        End();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::records,[](auto rules,unsigned n) {
        worldselect::RegisterUnitForms();
        worldselect::VerifyInput(worldselect::Word(worldselect::Word(0x1577f0c))==0xabde20);
        Call(0x1066540);
        for (auto ctor:{0x108e2c0,0x108e4b0}) Call(ctor);
        worldselect::Data grids;
        for (unsigned i=0;i<n;++i) worldselect::QueueView(grids,rules).Run(worldselect::QueueViewCase(i));
    });
}
