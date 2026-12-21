#include "unitfire_native.h"
#include "../src/moho/AttackerArchive.h"
#include "../src/moho/KoreLua.h"
#include "../src/moho/KoreReflection.h"
#include "resumefire_fixture.h"

namespace unitfire {
using namespace gpg;
struct Saved : Driver {
    Saved() {
        ATTACKER_RegisterReflection();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Shots),RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        Kore::RegisterSerialization(L);
    }
    template<class A> void Roots(A& a,Unit* shooter,Unit* victim) {
        for (auto ref:{REF_Make(shooter),REF_Make(victim),REF_Make(&sim),REF_Make(sim.mRules),
                       REF_Make(active[0].get()),REF_Make(&catalog.projectile),
                       REF_Make(&army.stages[2])}) {
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(ref);
            else a.PreRegisterOwned(ref);
        }
    }
    void Expose(CAiAttackerImpl& p) {
        auto* w=p.PrimaryWeapon();
        Check(w && w->Table().Push());
        Check(CScriptObject::Find(L,-1)==w);
        lua_setglobal(L,"active");
    }
    void Checkpoint(Unit* shooter,Unit* victim) {
        auto& external=army.stages[2];
        auto* current=static_cast<CAiAttackerImpl*>(shooter->mAttacker);
        auto& storage=shooter->mLifecycle->mAttacker;
        Check(storage.get()==current);
        Expose(*current);
        Check(!vm.Run(PrepareCheckpoint,"@before"));
        Check(!vm.Run("assert(not pcall(serialize.tostring,active._c_object))","@text"));
        FILE* file=std::fopen("resumefire64.tmp","w+b");
        Check(file!=nullptr);
        RRef owner{};
        {
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            Kore::LuaArchive session(a,L);
            Roots(a,shooter,victim);
            a.WritePointer(REF_Make(current),kTrackOwned,&owner);
            a.Write(RTYPE_Of<CTaskStage>(),&external,nullptr);
            Check(!a.mResets);
        }
        external.DestroyThreads();
        shooter->mAttacker=nullptr;
        storage.reset();
        std::rewind(file);
        for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
        std::rewind(file);
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            Kore::LuaArchive session(a,L);
            Roots(a,shooter,victim);
            auto* info=a.ReadPointer(&owner);
            Check(info->mObj && info->mType==RTYPE_Of<CAiAttackerImpl>());
            info->mState=kTrackOwned;
            current=static_cast<CAiAttackerImpl*>(info->mObj);
            storage.reset(current);
            shooter->mAttacker=current;
            a.Read(RTYPE_Of<CTaskStage>(),&external,nullptr);
        }
        Check(std::fgetc(file)==EOF);std::fclose(file);
        Check(current->mUnit==shooter && current->mThread.Get());
        Expose(*current);
        Check(!vm.Run(VerifyCheckpoint,"@after"));
    }
    void Test(const Sample&) {
        Battle([this](Unit* src,Unit* other){ Checkpoint(src,other); });
    }
};
} // namespace unitfire
int main(int argc,char** argv) {
    int rc=unitspawn::Cases<unitfire::Saved>(argc,argv);
    if (!rc && std::remove("resumefire64.tmp")) return 2;
    return rc;
}
