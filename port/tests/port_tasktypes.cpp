#include "tasktypes_fixture.h"
#include "../src/moho/Task.h"
#include "gpg/Archive.h"

using Stage = Moho::CTaskStage;
using Thread = Moho::CTaskThread;
using Link = Moho::STaskEventLinkage;
template<class T> using Weak = Moho::WeakPtr<T>;
using Type = gpg::RType;
using Ref = gpg::RRef;
static Type *stageType, *threadType, *linkType, *weakThreadType, *weakLinkType, *pointerType;
static void Setup() {
    Moho::TASK_RegisterReflection();
    gpg::SER_RunHelpers();
    stageType = gpg::RTYPE_Of<Stage>();
    threadType = gpg::RTYPE_Of<Thread>();
    linkType = gpg::RTYPE_Of<Link>();
    weakThreadType = gpg::RTYPE_Of<Weak<Thread>>();
    weakLinkType = gpg::RTYPE_Of<Weak<Link>>();
    Check(!Thread::FromWeakHead(nullptr) && !Link::FromWeakHead(nullptr));
}
static const char* Name(Type* t) { return t->GetName(); }
static unsigned FunctionMask(Type* t) {
    unsigned mask = 0;
    for (unsigned i = 0; i < 6; ++i) mask |= unsigned(t->mFuncs[i] != nullptr) << i;
    return mask;
}
static auto Interface(Type* type) {
    auto* iface = type->IsIndexed();
    Check(iface == type->IsPointer());
    return iface;
}
static Ref Subscript(const gpg::RIndexed* iface, void* ptr, int index) {
    return iface->SubscriptIndex(ptr, index);
}
static int Count(const gpg::RIndexed* iface, void* ptr) { return iface->GetCount(ptr); }
static std::string Text(Type* type, void* slot) { return type->GetLexical({slot, type}); }
static void Assign(void* ptr, Ref source) {
    gpg::TrackedPointerInfo tracked;
    tracked.mObj = source.mObj;
    tracked.mType = source.mType;
    Interface(pointerType)->AssignPointer(ptr, &tracked);
}

static Ref New(Type* t) { return t->NewRef(); }
static Ref CopyNew(Ref source) {
    Ref result;
    return *reinterpret_cast<Ref* (*)(Ref*, Ref*)>(source.mType->mFuncs[1])(&result, &source);
}
static void Delete(Ref value) { value.Delete(); }
static Ref Construct(Type* t, void* where) {
    Ref result;
    return *reinterpret_cast<Ref* (*)(Ref*, void*)>(t->mFuncs[3])(&result, where);
}
static Ref CopyConstruct(void* where, Ref source) {
    Ref result;
    return *reinterpret_cast<Ref* (*)(Ref*, void*, Ref*)>(source.mType->mFuncs[4])(&result, where, &source);
}
static void Destroy(Ref value) {
    reinterpret_cast<void (*)(void*)>(value.mType->mFuncs[5])(value.mObj);
}
static Ref NewThread() {
    gpg::SerConstructResult result;
    threadType->mSerLoadConstruct(nullptr, 0, nullptr, &result);
    Check(result.mLoadFields && result.mState == gpg::kTrackUnowned);
    return {result.mObj, result.mType};
}
static void CheckStage(Stage* s) {
    Check(s->mUnk10 && s->mRunning.Empty() && s->mWaiting.Empty());
}
static void CheckLink(Link* l) {
    Check(l->Empty() && !l->mWeakHead && !l->mThread.mOwner && !l->mThread.mNext);
}
struct Task final : Moho::CTask {
    explicit Task(Thread* t) : CTask(t) {}
    int Execute() override { return 0; }
};
static Moho::CTask* MakeTask(Thread* thread) { return new Task(thread); }
static void DeleteTask(Moho::CTask* task) { delete task; }
static int TaskCount() { return Moho::TaskInstanceCount(); }
static int ThreadCount() { return Moho::TaskThreadInstanceCount(); }

static void Archive(Ref stage) {
    const char* path = "tasktypes_port.tmp";
    FILE* f = std::fopen(path, "w+b");
    Check(f);
    std::shared_ptr<FILE> file(std::shared_ptr<FILE>{}, f);
    {
        gpg::BinaryWriteArchive out(file);
        out.Write(stageType, stage.mObj, nullptr);
        out.PreRegisterOwned(stage);
        for (int i = 0; i < 6; ++i)
            out.WritePointer(i % 3 == 1 ? Ref{} : stage, gpg::kTrackUnowned, nullptr);
    }
    pointerType = gpg::RTYPE_Of<Thread*>();
    std::rewind(f);
    {
        gpg::BinaryReadArchive in(file);
        in.Read(stageType, stage.mObj, nullptr);
        in.PreRegister(stage);
        for (int i = 0; i < 6; ++i) {
            auto* p = in.ReadPointer(nullptr);
            auto* type = i % 3 == 1 ? gpg::RTYPE_Of<Moho::CTask>() : stageType;
            auto target = gpg::REF_UpcastStatic({p->mObj, p->mType}, type);
            Check(target.mObj == (i % 3 == 1 ? nullptr : stage.mObj));
        }
        Check(std::fgetc(f) == EOF);
    }
    std::fclose(f);
    std::remove(path);
}
#include "tasktypes_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 500); }
