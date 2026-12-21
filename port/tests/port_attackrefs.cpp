#include "attackrefs_fixture.h"
#include "pointer_slot.h"
#include "../src/moho/AttackerTaskReflect.h"
#include "../src/moho/AiAttackerImpl.h"

namespace attackrefs {
using namespace gpg;
using namespace Moho;
struct Native {
    UnitWeapon guns[3];
    CAcquireTargetTask jobs[3];
    std::vector<UnitWeapon*> weapons;
    std::vector<CAcquireTargetTask*> tasks;
    static void Init() {
        ATTACKER_RegisterTasks();ATTACKER_RegisterTasks();
        SER_RunHelpers();
        Native d;
        bptest::Describe<UnitWeapon*>();
        bptest::Describe<decltype(weapons)>();
        bptest::TestPointerSlot(RTYPE_Of<UnitWeapon*>(),d.guns);
        bptest::Describe<CAcquireTargetTask*>();
        bptest::Describe<decltype(tasks)>();
        bptest::TestPointerSlot(RTYPE_Of<CAcquireTargetTask*>(),d.jobs);
    }
    static void Finish() {}
    template<class T> static T* Value(T* items,U n) { return n ? items+n-1:nullptr; }
    template<class T> static void Visit(U n,bool fill,U k,std::vector<T*>& v,T* records) {
        auto* id=RTYPE_Of<std::vector<T*>>();
        auto* index=id->IsIndexed();
        if (fill) {
            index->SetCount(&v,7);
            index->SetCount(&v,2);
            v[1]=Value(records,2);
            index->SetCount(&v,4);
            Check(v[1]==Value(records,2) && !v[2]);
            index->SetCount(&v,Count(n,k));
        }
        Check(v.size()==Count(n,k) && index->GetCount(&v)==int(Count(n,k)));
        for (U i=0;i<v.size();++i) {
            auto* expected=Value(records,Pick(n,k,i));
            auto ref=index->SubscriptIndex(&v,int(i));
            Check(ref.mObj==&v[i] && ref.mType==RTYPE_Of<T*>());
            if (fill) v[i]=expected;
            Check(v[i]==expected);
            if (!k) {
                auto obj=REF_MakeDynamic(v[i]);
                Check(obj.mObj==expected && obj.mType==RTYPE_Of<T>());
            }
        }
        if (fill) bptest::Lexical(id,&v);
    }
    void Save(FILE* f,U n) {
        Visit(n,true,0,weapons,guns);Visit(n,true,1,tasks,jobs);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& w:guns) a.PreRegisterOwned(REF_MakeDynamic(&w));
        for (auto& task:jobs) a.PreRegisterOwned(REF_MakeDynamic(&task));
        a.Write(RTYPE_Of<decltype(weapons)>(),&weapons,nullptr);
        a.Write(RTYPE_Of<decltype(tasks)>(),&tasks,nullptr);
        RRef owner{};
        a.WritePointer(REF_MakeDynamic(Value(jobs,n%4)),kTrackUnowned,&owner);
    }
    void Load(FILE* f,U n) {
        weapons.resize(9);weapons[3]=guns;
        tasks.resize(9);tasks[3]=jobs;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            for (auto& w:guns) a.PreRegister(REF_MakeDynamic(&w));
            for (auto& task:jobs) a.PreRegister(REF_MakeDynamic(&task));
            a.Read(RTYPE_Of<decltype(weapons)>(),&weapons,nullptr);
            a.Read(RTYPE_Of<decltype(tasks)>(),&tasks,nullptr);
            CAcquireTargetTask* out=nullptr;
            RRef owner{};
            a.Read(RTYPE_Of<CAcquireTargetTask*>(),&out,&owner);
            Check(out==Value(jobs,n%4));
        }
        Visit(n,false,0,weapons,guns);Visit(n,false,1,tasks,jobs);
    }
};
} // namespace attackrefs

int main(int argc,char** argv) {
    return cmdactionser::Cases<attackrefs::Native>(argc,argv,"attackrefs64.tmp");
}
