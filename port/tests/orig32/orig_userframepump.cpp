#include "script_state.h"
#include "taskcounts.h"
#include "engine_stats.h"
#include "../userframepump_fixture.h"

namespace pump {
static U& W(U address) { return *reinterpret_cast<U*>(address); }
struct Original : Calls {
    script32::State ui,shared;
    U data[0x500/4]{},view=P(data);
    U methods[12]{},driver=P(methods),clientsV[15]{},clients=P(clientsV);
    U ruleV[5]{},rules=P(ruleV),frame[4]{};
    U stage[5]{},task[6]{},vt[2]{};
    stats32::Node stat{};
    static inline Original* self;
    static U __cdecl SharedState() { return P(self->shared.wrapper); }
    static void __thiscall Update(U p,U vm) {
        Check(p==P(&self->rules) && vm==P(self->ui.wrapper));
        Check(!self->pending && !self->speedChanges);
        ++self->updates;
    }
    static U __thiscall Clients(U p) { Check(p==P(&self->driver));return P(&self->clients); }
    static int __thiscall Effective(U p) { Check(p==P(&self->clients));return self->Speed(); }
    static float __thiscall Skew(U p) { Check(p==P(&self->driver));return 0.f; }
    static bool __thiscall Available(U p) {
        Check(p==P(&self->driver) && self->updates==1);
        return self->Pending();
    }
    static U __thiscall Take(U p,U out) {
        Check(p==P(&self->driver));
        W(out)=P(self->frame);
        self->frame[2]=U(self->t.Tick(self->taken));
        self->frame[3]=self->t.Finished(self->taken);
        ++self->taken;
        return out;
    }
    // Frame publication has separate coverage. This boundary copies only
    // the two fields read by the original player's consumption loop.
    static void __stdcall Apply(U session,U next) {
        Check(session==self->view && next==P(self->frame));
        W(session+0x474)=W(next+8);
        W(session+0x478)=W(next+12);
    }
    static int __thiscall Tick(U p) {
        Check(p==P(self->task));
        float fraction;
        std::memcpy(&fraction,&W(self->view+0x47c),4);
        self->Stage(int(W(self->view+0x474)),W(self->view+0x478)!=0,fraction,self->stat.mValue);
        return 1;
    }
    static U __cdecl Collect(U state,U what,U arg) {
        Check(what==11 || what==2);
        return Call(0xed8960,{},{state,what,arg});
    }
    static U Bytes(U L) { return W(W(L+4)+4); }
    Original() {
        self=this;
        HookJump(0xac1100,reinterpret_cast<void*>(SharedState));
        HookJump(0xa89f20,reinterpret_cast<void*>(Apply));
        HookJump(0xecf080,reinterpret_cast<void*>(Collect));
        ruleV[4]=P(reinterpret_cast<void*>(Update));
        methods[3]=P(reinterpret_cast<void*>(Clients));
        methods[8]=P(reinterpret_cast<void*>(Available));
        methods[9]=P(reinterpret_cast<void*>(Take));
        methods[11]=P(reinterpret_cast<void*>(Skew));
        clientsV[14]=P(reinterpret_cast<void*>(Effective));
        W(0x18f0698)=P(&driver);
        W(0x18f957c)=P(&stat);
        W(view+0x28)=P(ui.wrapper);
        W(view+0x2c)=P(stage);
        W(view+0x30)=P(&rules);
        Call(0x408d00,{P(stage)});
        Call(0x4080f0,{0,0,0,0,P(task)});
        vt[1]=P(reinterpret_cast<void*>(Tick));
        task[0]=P(vt);
        Call(0x408e30,{0,0,0,0,P(task),P(stage)},{0});
        for (U L:{ui.Get(),shared.Get()}) Call(0xed8960,{},{L,2,1});
    }
    ~Original() {
        Call(0x408d40,{},{P(stage)});
        Call(0x408150,{0,P(task)});
        W(0x18f0698)=W(0x18f957c)=0;
    }
    void Advance(U i) {
        Begin(i);
        W(view+0x474)=U(t.Start());
        W(view+0x478)=t.Complete();
        W(view+0x47c)=Bits(t.Fraction());
        W(view+0x490)=t.Held();
        *reinterpret_cast<unsigned char*>(0x18ca636)=t.RunFree();
        if (i%97==4) {
            for (auto* vm:{&ui,&shared}) {
                Call(0xed8960,{},{vm->Get(),0,0});
                Check(!vm->Run(allocate));
                Check(Bytes(vm->Get())>=262144);
            }
        }
        Call(0xa8bcb0,{0,0,0,0,0,view},{Bits(t.Elapsed())});
        Summary(Bytes(ui.Get())<262144,Bytes(shared.Get())<262144);
    }
};
} // namespace pump
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    return pump::Run<pump::Original>(argc,argv);
}
