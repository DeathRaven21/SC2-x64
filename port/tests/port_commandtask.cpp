#include "commandtask_native.h"

namespace commandtest {
using namespace command64;
static void Trace() { Counts(TaskInstanceCount(),CommandTaskInstanceCount()); }
static void Life() {
    Trace();
    CTaskThread thread(CTaskThread::Blank{});
    int opaque[2]{};
    auto* u=reinterpret_cast<Unit*>(&opaque[0]);
    auto* s=reinterpret_cast<Sim*>(&opaque[1]);
    EAiResult out=AIRESULT_Success;
    Probe parent(&thread,u,s,&out);
    Check(thread.mTaskTop==&parent && parent.mOwned && !parent.mNext && !parent.mUnknown24);
    Check(parent.mResultOut==&out && !out && !parent.mResult);
    parent.mResult=AIRESULT_Ignored;
    Trace();
    {
        Probe child(static_cast<CCommandTask&>(parent));
        Check(child.mResultOut==&parent.mResult && !parent.mResult && !child.mResult);
        Check(child.mUnit==u && child.mSim==s && child.mThread==&thread);
        Check(child.mNext==&parent && child.mOwned && thread.mTaskTop==&child);
        *child.mResultOut=AIRESULT_Fail;
        Trace();
    }
    Check(thread.mTaskTop==&parent && parent.mResult==AIRESULT_Fail);
    auto* p=new Probe(nullptr,nullptr,nullptr,nullptr);
    Trace();
    delete p;
    Trace();
}

struct Native {
    Probe task;
    Native() {
        auto* t=gpg::RTYPE_Of<CCommandTask>();
        auto* e=gpg::RTYPE_Of<EAiResult>();
        Check(t->mBases.size()==1 && !t->mBases[0].mOffset && t->mBases[0].mType==gpg::RTYPE_Of<CTask>());
        Check(t->mSize==sizeof(task) && e->mSize==4 && e->mSerLoad && e->mSerSave);
        Check(!task.mUnit && !task.mSim && !task.mResultOut && !task.mThread);
        std::printf("%s %d %s %d\n",t->GetName(),t->mVersion,e->GetName(),e->mVersion);
    }
    void Save(FILE* f,U n) {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(gpg::REF_MakeDynamic(static_cast<CCommandTask*>(&task)));
        for (U i=0;i<n;++i) {
            auto result=EAiResult(Result(i));
            gpg::RRef owner{};
            WriteCommandTaskPointer(a,Exists(i)? &task:nullptr,&owner);
            a.Write(gpg::RTYPE_Of<EAiResult>(),&result,nullptr);
        }
    }
    void Load(FILE* f,U n) {
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(gpg::REF_MakeDynamic(static_cast<CCommandTask*>(&task)));
        CCommandTask* q=nullptr;
        for (U i=0;i<n;++i) {
            gpg::RRef owner{};
            ReadCommandTaskPointer(a,q,&owner);
            EAiResult result{};
            a.Read(gpg::RTYPE_Of<EAiResult>(),&result,nullptr);
            Check(result==Result(i) && q==(Exists(i)? &task:nullptr));
            std::printf("%d %s %u\n",result,AiResultName(result),q!=nullptr);
        }
    }
};
} // namespace commandtest

int main(int argc,char** argv) {
    command64::Register();
    commandtest::Life();
    commandtest::Trace();
    auto rc=anires::Run<commandtest::Native>(argc>1 ? std::atoi(argv[1]) : 256,"commandtask64.tmp");
    commandtest::Trace();
    return rc;
}
