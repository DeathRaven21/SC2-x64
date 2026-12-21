#include "transfer_lua.h"
#include "capturetransfer_fixture.h"
#include "../src/moho/CommandCapture.h"

namespace completion {
struct Factory : CommandTaskFactory { using CommandTaskFactory::Capture; };
struct World : transferlua::Native {
    Unit& captor=guards[0];
    explicit World(const Session& q,const std::string& members):transferlua::Native(q) {
        Category("transportation",0);
        Check(!vm.Run(q.Program(members).c_str(),"@completion"));
        Attach(captor,"captor");
        captor.mArmy=&target;captor.mCommandQueue=&queue;
        captor.mVariable.mTransform28={{1,0,0,0},{17,2,16}};
        captor.mVariable.mLayer=LAYER_Land;
        captor.GetAttributes().mValues[19]=4;
        eng.mEconomy.mCaptureRate=q.Rate();
        maker.mEconomy.mBuildTime=q.Time();maker.mEconomy.mCaptureTimeMult=.75f;
        builder.mAttachedEntities.clear();
        builder.mVariable.mLayer=LAYER_Land;
        builder.mVariable.mUnknown115=builder.mUnknown1A1=false;
        builder.mConstant.mEntity.value=n+0xc0000001u;
        parent.mUnit=&captor;
        command.mVariable.mType=UNITCOMMAND_Capture;
        command.mTarget.mType=STITARGET_Entity;
        command.mTarget.mEntity.Set(&builder);
    }
    void Run() {
        auto* task=dynamic_cast<CUnitCaptureTask*>(Factory{}.Capture(parent,command.mTarget));
        Check(task && task->Subscribed() && thread->mTaskTop==task);
        for (U tick=0;;++tick) {
            Check(tick<32);
            auto result=task->Execute();
            Show(U(result));Show(task->mProgress);Show(task->mRequired);
            if (result<0) break;
        }
        delete task;
        Check(!command.First());
        command.mTarget={};
        Show(Bits(target.UnitCap()));Show(target.IgnoreUnitCap());
        Show(builder.IsDestroyed());Show(U(sim.mDestroyed.size()));
        Show(Bits(builder.mCaptureRate));Show(Bits(actor.mVariable.mUnknown1C[0]));
        Show(actor.mUnitVariable.mUnknown18);
    }
};
} // namespace completion

int main(int argc,char** argv) {
    return completion::Cases<completion::World>(argc,argv);
}
