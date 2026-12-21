#include "cmdscript_fixture.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandScript.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace cmdscript {
using namespace Moho;
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    LuaInitGroups groups;
    ScriptTaskLuaBindings bindings{groups};
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Sim sim;
    EntityDB db;
    Entity target;
    RUnitBlueprint bp{"unit",&rules};
    Unit unit{&sim};
    CUnitCommand command;
    CUnitCommandQueue queue{&unit};
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitScriptTask* task=nullptr;
    Native() {
        CScriptObject::Register(L);
        groups.sim.Apply(L);lua_settop(L,0);
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        Script(source);
        lua_getglobal(L,"unit");Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mLua=L;sim.mEntities=&db;
        target.mConstant.mEntity.value=139;target.mVariable.mTransform28.position={26.75f,2,31.5f};
        Check(db.Index(target));
        bp.mFootprint={3,4,1,0,0,-50,50};
        unit.mConstant.mBlueprint=&bp;unit.mConstant.mEntity.value=1;
        unit.mCommandQueue=&queue;
        queue.mCommands.emplace_back(&command);
    }
    ~Native() { queue.mCommands.clear();db.Unindex(target); }
    void Script(const std::string& code) {
        if (vm.Run(code.c_str(),"@script")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));std::abort();
        }
    }
    void Start(const std::string& s) {
        Script(s);
        lua_getglobal(L,"data");LuaObject data(L,-1);lua_pop(L,1);
        command.mData=data;
        command.mVariable.mType=UNITCOMMAND_Script;
        unit.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        task=dynamic_cast<CUnitScriptTask*>(CommandTaskFactory{}.CreateTask(&parent,unit,command));
        Check(task && thread.mTaskTop==task && task->mCommand==&command && task->Subscribed());
        Check(task->GetDerivedObjectRef().mObj==task);
        Show(parent.mResult);
        std::printf("%s ",task->mPath.c_str());
    }
    int Tick() {
        int result=task->Execute();
        Show(result);Show(parent.mResult);Show(task->mUnknown24);
        auto* child=thread.mTaskTop;
        Show(child!=task);
        if (child==task) return result;
        auto* move=dynamic_cast<CUnitMoveTask*>(child);
        Check(move && move->mParent==task && !move->mCommand.Get());
        Show(Bits(move->mGoal.x));Show(Bits(move->mGoal.y));Show(Bits(move->mRadiusSquared));
        delete move;Check(thread.mTaskTop==task);
        return result;
    }
    void Notify(bool waiting) {
        task->mUnknown24=13;thread.mPending=7;
        if (waiting) thread.StartWaiting();
        command.NotifyListeners();
        Show(task->mUnknown24);Show(thread.mPending);Show(thread.mWaiting);
        task->SetAIResult(AIRESULT_Ignored);Show(parent.mResult);
        Check(thread.mTaskTop==task);
    }
    void Fault() {
        Start("beginCase(0)");
        Script("instance.TaskTick=function(self) self:SetAIResult(2) error('interrupted') end");
        Check(task->Execute()==kTaskDone && parent.mResult==AIRESULT_Fail && !lua_gettop(L));
        delete task;Check(thread.mTaskTop==&parent);
    }
    void Drop() {
        delete task;Check(thread.mTaskTop==&parent);
        Show(parent.mResult);Check(lua_gettop(L)==0);
        lua_getglobal(L,"log");std::puts(lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace cmdscript
int main(int argc,char** argv) { return cmdscript::Run<cmdscript::Native>(argc,argv); }
