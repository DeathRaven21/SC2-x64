#include "../src/moho/CommandScript.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "cmdscriptser_fixture.h"
extern "C" {
#include <lua.h>
}

namespace cmdscriptser {
using namespace Moho;
using namespace gpg;
using Task=CUnitScriptTask;
struct Native {
    ScriptState state;
    lua_State* L=state.Get();
    Sim sim;
    Unit unit{&sim};
    CUnitCommand command;
    EAiResult result=AIRESULT_Unknown;
    RType* type=RTYPE_Of<Task>();
    static void Init() {
        COMMAND_RegisterScriptTask();
        SER_RunHelpers();
        auto* type=bptest::Describe<Task>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        RRef ref{};
        alignas(Task) unsigned char buf[sizeof(Task)];
        reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
        auto* t=static_cast<Task*>(ref.mObj);
        Check(ref.mObj==buf && ref.mType==type);
        Check(REF_UpcastStatic(ref,RTYPE_Of<CScriptObject>()).mObj==static_cast<CScriptObject*>(t));
        Check(REF_UpcastStatic(ref,RTYPE_Of<Listener<ECommandEvent>>()).mObj==
              static_cast<Listener<ECommandEvent>*>(t));
        Check(!t->mUnit && !t->mCommand && !t->mData.State() && t->mPath.empty());
        reinterpret_cast<Destroy>(type->mFuncs[5])(buf);
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    Native() { CScriptObject::Register(L);sim.mLua=L; }
    void Run(const std::string& code) { Check(!state.Run(code.c_str(),"@task") && !lua_gettop(L)); }
    void Save(FILE* file,U n) {
        auto ref=type->NewRef();
        auto& t=*static_cast<Task*>(ref.mObj);
        t.mUnit=&unit;t.mSim=&sim;t.mUnknown24=int(n%5);
        t.mResultOut=&result;t.mResult=EAiResult(n%4);
        t.mCommand=(n&1)?&command:nullptr;
        t.mPath="/lua/sim/tasks/Transient.lua";
        Run(Setup(n));
        lua_getglobal(L,"current");Check(t.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        Run(registerMeta);
        if (n&2) {
            lua_getglobal(L,"payload");t.mData=LuaObject(L,-1);lua_pop(L,1);
        }
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(a,L);
        for (auto root:{REF_Make(&unit),REF_Make(&sim),REF_Make(&command),REF_Make(&result),ref})
            a.PreRegisterOwned(root);
        if (n%3) type->mSerSave(&a,&t,0,nullptr);
        else a.Write(type,&t,nullptr);
        ref.Delete();
        Check(!lua_gettop(L));
    }
    void Load(FILE* file,U n) {
        auto ref=type->NewRef();
        auto& t=*static_cast<Task*>(ref.mObj);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(a,L);
        for (auto root:{REF_Make(&unit),REF_Make(&sim),REF_Make(&command),REF_Make(&result),ref})
            a.PreRegister(root);
        if (n%3) type->mSerLoad(&a,&t,0,nullptr);
        else a.Read(type,&t,nullptr);
        Check(t.mUnit==&unit && t.mSim==&sim && t.mUnknown24==int(n%5));
        Check(t.mResultOut==&result && t.mResult==EAiResult(n%4));
        Check(t.mCommand==((n&1)?&command:nullptr) && !t.Subscribed() && t.mPath.empty());
        Check(t.Table().Push() && CScriptObject::Find(L,-1)==&t);
        lua_setglobal(L,"current");
        if (n&2) {
            Check(t.mData.Push());lua_setglobal(L,"payload");
            Run(Verify(n));
            Check(t.Execute()==int(n%17)-4);
        } else Check(!t.mData.State());
        ref.Delete();
        Check(!lua_gettop(L));
    }
};
} // namespace cmdscriptser
int main(int argc,char** argv) {
    return cmdscriptser::Cases<cmdscriptser::Native>(argc,argv,"cmdscriptser64.tmp");
}
