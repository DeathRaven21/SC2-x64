// port64_taskser.exe: runs tests/taskser_script.inc against the 64-bit port of the task classes' reflection and
// save / load. The test's own task class is registered the way a game task class is: a type with CTask as its base
// and a serializer that writes the base part and then its two numbers.
#include "../src/moho/Task.h"
#include "gpg/Archive.h"
#include "gpg/RType.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace Moho;

static void ScriptTaskGone(int id);
static int ScriptExec(int id, int* value);

struct TestTask : CTask {
    int mId, mValue;
    TestTask(int id, int value) : CTask(nullptr), mId(id), mValue(value) {}
    ~TestTask() override { ScriptTaskGone(mId); }
    int Execute() override { return ScriptExec(mId, &mValue); }
};
typedef CTaskStage TStage; typedef CTaskThread TThread; typedef TestTask TTask; typedef CTaskEvent TEvent; typedef DListNode TNode;

static gpg::RRef* TestTaskNew(gpg::RRef* out) { *out = gpg::REF_Make(new TestTask(0, 0)); return out; }
static void TestTaskDelete(void* p) { delete static_cast<TestTask*>(p); }
static void TestTaskSave(gpg::WriteArchive* a, void* obj, int, gpg::RRef*) {
    gpg::RRef none; TestTask* t = static_cast<TestTask*>(obj);
    a->Write(gpg::RTYPE_Of<CTask>(), static_cast<CTask*>(t), &none); a->WriteInt(t->mId); a->WriteInt(t->mValue);
}
static void TestTaskLoad(gpg::ReadArchive* a, void* obj, int, gpg::RRef*) {
    gpg::RRef none; TestTask* t = static_cast<TestTask*>(obj);
    a->Read(gpg::RTYPE_Of<CTask>(), static_cast<CTask*>(t), &none); a->ReadInt(&t->mId); a->ReadInt(&t->mValue);
}
class TestTaskTypeInfo : public gpg::RType {
public:
    TestTaskTypeInfo() { gpg::RTYPE_Register(&typeid(TestTask), this); }
    const char* GetName() const override { return "TestTask"; }
    void Init() override {
        gpg::RField base; base.mType = gpg::RTYPE_Of<CTask>(); base.mName = base.mType->GetName(); AddBase(base);
        mSerSave = &TestTaskSave; mSerLoad = &TestTaskLoad;
        mFuncs[0] = reinterpret_cast<void*>(&TestTaskNew); mFuncs[2] = reinterpret_cast<void*>(&TestTaskDelete);
    }
};

static const char* kPath = "taskser_port.tmp";
static void A_setup() { TASK_RegisterReflection(); static TestTaskTypeInfo sType; }
static TStage* A_newStage() { return new CTaskStage; }
static void A_delStage(TStage* s) { delete s; }
static TEvent* A_newEvent() { return new CTaskEvent; }
static void A_delEvent(TEvent* e) { delete e; }
static TThread* A_newThread(TStage* s) { return new CTaskThread(s); }
static TTask* A_newTask(int id, int value) { return new TestTask(id, value); }
static void A_attach(TTask* t, TThread* th, bool owned) { CTask::Attach(t, th, owned); }
static TThread* A_stageNewThread(TStage* s, TTask* t, bool owned) { return s->NewThread(t, owned); }
static void A_startWait(TThread* th) { th->StartWaiting(); }
static bool A_evWait(TEvent* e, TThread* th) { return e->Wait(th) != nullptr; }
static void A_tick(TStage* s) { s->Tick(); }
static TThread* A_threadOf(TNode* n) { return static_cast<CTaskThread*>(n); }
static TThread* A_linkThread(TNode* n) { return static_cast<STaskEventLinkage*>(n)->mThread.Get(); }
static TTask* A_top(TThread* th) { return static_cast<TestTask*>(th->mTaskTop); }
static TTask* A_next(TTask* t) { return static_cast<TestTask*>(t->mNext); }
static TThread* A_taskThread(TTask* t) { return t->mThread; }
static int A_taskCount() { return TaskInstanceCount(); }
static int A_threadCount() { return TaskThreadInstanceCount(); }
static unsigned A_save(TStage** stages, int ns, TEvent** events, int ne, unsigned* size) {
    {
        std::shared_ptr<FILE> file(fopen(kPath, "wb"), fclose);
        gpg::BinaryWriteArchive w(file);
        for (int s = 0; s < ns; s++) w.PreRegisterOwned(gpg::REF_Make(stages[s]));
        for (int s = 0; s < ns; s++) { gpg::RRef none; w.Write(gpg::RTYPE_Of<CTaskStage>(), stages[s], &none); }
        for (int e = 0; e < ne; e++) { gpg::RRef none; w.Write(gpg::RTYPE_Of<CTaskEvent>(), events[e], &none); }
        w.Close();
    }
    FILE* f = fopen(kPath, "rb"); unsigned h = 2166136261u, n = 0; int c;
    while ((c = fgetc(f)) != EOF) { h = (h ^ static_cast<unsigned>(c)) * 16777619u; n++; }
    fclose(f); *size = n; return h;
}
static void A_load(TStage** stages, int ns, TEvent** events, int ne) {
    std::shared_ptr<FILE> file(fopen(kPath, "rb"), fclose);
    gpg::BinaryReadArchive r(file);
    for (int s = 0; s < ns; s++) r.PreRegister(gpg::REF_Make(stages[s]));
    for (int s = 0; s < ns; s++) { gpg::RRef none; r.Read(gpg::RTYPE_Of<CTaskStage>(), stages[s], &none); }
    for (int e = 0; e < ne; e++) { gpg::RRef none; r.Read(gpg::RTYPE_Of<CTaskEvent>(), events[e], &none); }
}
#include "taskser_script.inc"
int main(int argc, char** argv) { setvbuf(stdout, nullptr, getenv("SC2_UNBUFFERED") ? _IONBF : _IOFBF, 1 << 16); return RunScript(argc > 1 ? atoi(argv[1]) : 3000); }
