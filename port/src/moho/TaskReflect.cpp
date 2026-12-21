// Moho task system, reflection and save / load: literal 64-bit port of exe 0x406610 .. 0x407e60 (STaskEventLinkage,
// CTaskEvent, WeakPtr<STaskEventLinkage>), 0x407fc0 .. 0x409400 (CTask, CTaskThread, CTaskStage type infos and
// serializers) and 0x409400 .. 0x40b400 (WeakPtr<CTaskThread>, the type of CTaskThread*, pointer helpers).
// The original has one out-of-line copy of each small helper per use; here the weak-pointer and pointer types are
// templates.
//
// Stream formats (what the serializers below write):
//   STaskEventLinkage  its WeakPtr<CTaskThread>
//   CTaskEvent         bool set; each linkage as an owned pointer; a null pointer
//   WeakPtr<T>         the target as an unowned pointer
//   CTask              the task below it as an unowned pointer (read back and thrown away on load: the thread's
//                      own list rebuilds the stack)
//   CTaskThread        stage as an unowned pointer; int pending; bool waiting; per task from the top: bool owned and
//                      the task as an owned or unowned pointer; bool false and a null pointer
//   CTaskStage         bool flag; running threads as owned pointers; null; waiting threads as owned pointers; null
//
// Known differences: mSize is sizeof() of this build (see RTypeBuiltin.cpp).
#include "Task.h"
#include "RWeakPtrType.h"
#include "gpg/Archive.h"
#include "gpg/RType.h"
#include "gpg/Str.h"
#include <new>

namespace Moho {

using gpg::RRef;
using gpg::RType;
using gpg::ReadArchive;
using gpg::WriteArchive;
using gpg::TrackedPointerInfo;
using gpg::RTYPE_Of;
using gpg::REF_Make;
using gpg::REF_UpcastStatic;

namespace {

// 0x409fb0 (CTask), 0x40aae0 (CTaskThread), 0x407d90 (STaskEventLinkage), 0x40b4f0 (CTaskStage): reads a pointer and
// casts it; the tracked state stays as it is.
template <class T> T* ReadUnowned(ReadArchive* archive, RRef* owner) {
    return RWeakPtrType<T>::ReadTarget(archive, owner);
}
// 0x409f40 (CTask), 0x40a0b0 (CTaskThread), 0x407760: the same, and the object is marked as owned.
template <class T> T* ReadOwned(ReadArchive* archive, RRef* owner) {
    TrackedPointerInfo* info = archive->ReadPointer(owner);
    if (!info->mObj) return nullptr;
    RRef ref;
    ref.mObj = info->mObj;
    ref.mType = info->mType;
    T* object = static_cast<T*>(REF_UpcastStatic(ref, RTYPE_Of<T>()).mObj);
    info->mState = gpg::kTrackOwned;
    return object;
}

// The helper objects (gpg::SerSaveLoadHelper<T> and gpg::SerConstructHelper<T> in the exe's RTTI): Init installs the
// two functions in the type. 0x406ff0, 0x407360, 0x4094c0, 0x409850, 0x409950.
using gpg::SerSaveLoadHelper;
using gpg::SerConstructHelper;

// ---------------------------------------------------------------------------------------------------------------
// The type of T* (CTaskThread*: object 0x1935540 built on first use by 0x40ab80, vtables 0x133ab10 / 0x133ab40).

template <class T> RType* PointerTypeOf();

template <class T> class RPointerType : public RType, public gpg::RIndexed {
public:
    RPointerType() { gpg::RTYPE_Register(&typeid(T*), this, ".PAVCTaskThread@Moho@@"); }                   // 0x40ad30
    const char* GetName() const override {                                       // 0x40ac40
        static std::string sName = std::string(RTYPE_Of<T>()->GetName()) + "*";
        return sName.c_str();
    }
    std::string GetLexical(const RRef& ref) const override {                     // 0x40add0
        T* target = *static_cast<T* const*>(ref.mObj);
        if (!target) return std::string("NULL", 4);
        RRef r = REF_Make(target);
        return "[" + RTYPE_Of<T>()->GetLexical(r) + "]";
    }
    const gpg::RIndexed* IsIndexed() const override { return this; }   // 0x40af50
    const gpg::RIndexed* IsPointer() const override { return this; }   // 0x40af60
    void Init() override {                                                       // 0x40ada0 (no Finish)
        mUnk60 = true;
        mSize = static_cast<int>(sizeof(T*));
        mFuncs[0] = reinterpret_cast<void*>(&FnNew);
        mFuncs[3] = reinterpret_cast<void*>(&FnConstruct);
        mFuncs[1] = reinterpret_cast<void*>(&FnCopyNew);
        mFuncs[4] = reinterpret_cast<void*>(&FnCopyConstruct);
        mFuncs[2] = reinterpret_cast<void*>(&FnDelete);
    }
    // interface slot 0: 0x40af80: element [index] of the array the pointer points at
    RRef SubscriptIndex(void* pointerObject, int index) const override {
        T* first = *static_cast<T**>(pointerObject);
        return REF_Make(index == 0 ? first : first + index);
    }
    // interface slot 1: 0x40af70
    int GetCount(void* pointerObject) const override { return *static_cast<T**>(pointerObject) ? 1 : 0; }
    // interface slot 3: 0x40afd0
    void AssignPointer(void* pointerObject, const TrackedPointerInfo* tracked) const override {
        RRef src;
        src.mObj = tracked->mObj;
        src.mType = tracked->mType;
        *static_cast<T**>(pointerObject) = static_cast<T*>(REF_UpcastStatic(src, RTYPE_Of<T>()).mObj);
    }

    static RRef MakeRef(T** p) {                                                 // 0x40a780
        RRef r;
        r.mObj = p;
        r.mType = PointerTypeOf<T>();
        return r;
    }
    // 0x40b480: the pointer variable a reference stands for
    static T** FromRef(RRef* src) { return static_cast<T**>(REF_UpcastStatic(*src, PointerTypeOf<T>()).mObj); }
    static RRef* FnNew(RRef* out) { *out = MakeRef(static_cast<T**>(operator new(sizeof(T*)))); return out; }   // 0x40b0e0: not initialised
    static RRef* FnCopyNew(RRef* out, RRef* src) {                               // 0x40b120
        T** p = static_cast<T**>(operator new(sizeof(T*)));
        if (p) *p = *FromRef(src);
        *out = MakeRef(p);
        return out;
    }
    static void FnDelete(void* p) { operator delete(p); }                        // 0x40b0b0
    static RRef* FnConstruct(RRef* out, void* place) { *out = MakeRef(static_cast<T**>(place)); return out; }   // 0x40b1b0
    static RRef* FnCopyConstruct(RRef* out, void* place, RRef* src) {            // 0x40b1e0
        if (place) *static_cast<T**>(place) = *FromRef(src);
        *out = MakeRef(static_cast<T**>(place));
        return out;
    }
};

// 0x40ab80: the type object is built on first use.
template <class T> RType* PointerTypeOf() {
    static RPointerType<T> sObject;
    static RType* sType = nullptr;                                               // 0x18c978c
    if (!sType) sType = gpg::RTYPE_Lookup(&typeid(T*));
    return sType;
}

// ---------------------------------------------------------------------------------------------------------------
// STaskEventLinkage (type object 0x18caf98, vtable 0x133a904; serializer helper 0x18caffc)

RRef* LinkageNew(RRef* out) { *out = REF_Make(new STaskEventLinkage); return out; }                 // 0x4074f0
void LinkageDelete(void* p) { delete static_cast<STaskEventLinkage*>(p); }                          // 0x407540
RRef* LinkageConstruct(RRef* out, void* place) {                                                    // 0x407560
    STaskEventLinkage* p = place ? new (place) STaskEventLinkage : nullptr;
    *out = REF_Make(p);
    return out;
}
void LinkageDestroy(void* p) { static_cast<STaskEventLinkage*>(p)->~STaskEventLinkage(); }          // 0x4075b0

class STaskEventLinkageTypeInfo : public RType {
public:
    STaskEventLinkageTypeInfo() { gpg::RTYPE_Register(&typeid(STaskEventLinkage), this, ".?AUSTaskEventLinkage@Moho@@"); }          // 0x406610
    const char* GetName() const override { return "STaskEventLinkage"; }                            // 0x4066a0
    void Init() override {                                                                          // 0x406670
        mSize = static_cast<int>(sizeof(STaskEventLinkage));
        mFuncs[0] = reinterpret_cast<void*>(&LinkageNew);
        mFuncs[3] = reinterpret_cast<void*>(&LinkageConstruct);
        mFuncs[2] = reinterpret_cast<void*>(&LinkageDelete);
        mFuncs[5] = reinterpret_cast<void*>(&LinkageDestroy);
        Finish();
    }
};
void LinkageLoad(ReadArchive* archive, void* object, int, RRef*) {                                  // 0x406760
    RRef owner;
    archive->Read(RTYPE_Of<WeakPtr<CTaskThread>>(), &static_cast<STaskEventLinkage*>(object)->mThread, &owner);
}
void LinkageSave(WriteArchive* archive, void* object, int, RRef*) {                                 // 0x4067b0 -> 0x407660
    RRef owner;
    archive->Write(RTYPE_Of<WeakPtr<CTaskThread>>(), &static_cast<STaskEventLinkage*>(object)->mThread, &owner);
}

// ---------------------------------------------------------------------------------------------------------------
// CTaskEvent (type object 0x18cb010, vtable 0x133a988; serializer helper 0x18cb074)

class CTaskEventTypeInfo : public RType {
public:
    CTaskEventTypeInfo() { gpg::RTYPE_Register(&typeid(CTaskEvent), this, ".?AVCTaskEvent@Moho@@"); }                        // 0x406860
    const char* GetName() const override { return "CTaskEvent"; }                                   // 0x4068d0
    void Init() override { mSize = static_cast<int>(sizeof(CTaskEvent)); Finish(); }                // 0x4068c0
};
void EventLoad(ReadArchive* archive, void* object, int, RRef*) {                                    // 0x406c40 + 0x406db0
    CTaskEvent* event = static_cast<CTaskEvent*>(object);
    archive->ReadBool(&event->mSet);
    for (;;) {
        RRef owner;
        STaskEventLinkage* link = ReadOwned<STaskEventLinkage>(archive, &owner);
        if (!link) return;
        link->MoveToTailOf(&event->mLinkages);
    }
}
void EventSave(WriteArchive* archive, void* object, int, RRef*) {                                   // 0x406c70 + 0x406d30
    CTaskEvent* event = static_cast<CTaskEvent*>(object);
    archive->WriteBool(event->mSet);
    for (DListNode* node = event->mLinkages.mNext; node != &event->mLinkages; node = node->mNext) {
        RRef owner;
        archive->WritePointer(REF_Make(static_cast<STaskEventLinkage*>(node)), gpg::kTrackOwned, &owner);
    }
    RRef owner;
    archive->WritePointer(REF_Make(static_cast<STaskEventLinkage*>(nullptr)), gpg::kTrackUnowned, &owner);
}

// ---------------------------------------------------------------------------------------------------------------
// CTask (type object 0x18cb088, vtable 0x133a9fc; serializer helper 0x18cb0ec)

class CTaskTypeInfo : public RType {
public:
    CTaskTypeInfo() { gpg::RTYPE_Register(&typeid(CTask), this, ".?AVCTask@Moho@@"); }                                  // 0x407fc0
    const char* GetName() const override { return "CTask"; }                                        // 0x408030
    void Init() override { mSize = static_cast<int>(sizeof(CTask)); Finish(); }                     // 0x408020
};
void TaskLoad(ReadArchive* archive, void*, int, RRef*) {                                            // 0x4082a0
    // The pointer is read into a copy of the task's mNext and the copy is dropped: the field itself is not written.
    RRef owner;
    ReadUnowned<CTask>(archive, &owner);
}
void TaskSave(WriteArchive* archive, void* object, int, RRef*) {                                    // 0x4082e0
    RRef owner;
    archive->WritePointer(gpg::REF_MakeDynamic(static_cast<CTask*>(object)->mNext), gpg::kTrackUnowned, &owner);
}

// ---------------------------------------------------------------------------------------------------------------
// CTaskThread (type object 0x18cb100, vtable 0x133aa3c; construct helper 0x18cb164; serializer helper 0x18cb178)

class CTaskThreadTypeInfo : public RType {
public:
    CTaskThreadTypeInfo() { gpg::RTYPE_Register(&typeid(CTaskThread), this, ".?AVCTaskThread@Moho@@"); }                      // 0x4083b0
    const char* GetName() const override { return "CTaskThread"; }                                  // 0x408420
    void Init() override { mSize = static_cast<int>(sizeof(CTaskThread)); Finish(); }               // 0x408410
};
void ThreadConstruct(ReadArchive*, int, RRef*, gpg::SerConstructResult* result) {                   // 0x4088f0 -> 0x408900
    RRef ref = REF_Make(new CTaskThread(CTaskThread::Blank()));
    result->mObj = ref.mObj;
    result->mType = ref.mType;
    result->mState = gpg::kTrackUnowned;
}
void ThreadDelete(void* p) { delete static_cast<CTaskThread*>(p); }                                 // 0x409e30
void ThreadLoad(ReadArchive* archive, void* object, int, RRef* owner) {                             // 0x4089f0 -> 0x40b2b0
    CTaskThread* thread = static_cast<CTaskThread*>(object);
    RRef none;
    thread->mStage = ReadUnowned<CTaskStage>(archive, &none);
    archive->ReadInt(&thread->mPending);
    archive->ReadBool(&thread->mWaiting);
    // 0x408b50: the task stack, from the top
    CTask** slot = &thread->mTaskTop;
    for (;;) {
        bool owned;
        archive->ReadBool(&owned);
        *slot = owned ? ReadOwned<CTask>(archive, owner) : ReadUnowned<CTask>(archive, owner);
        CTask* task = *slot;
        if (!task) return;
        task->mOwned = owned;
        task->mThread = thread;
        slot = &task->mNext;
    }
}
void ThreadSave(WriteArchive* archive, void* object, int, RRef* owner) {                            // 0x408a10 -> 0x40b310
    CTaskThread* thread = static_cast<CTaskThread*>(object);
    RRef none;
    archive->WritePointer(REF_Make(thread->mStage), gpg::kTrackUnowned, &none);
    archive->WriteInt(thread->mPending);
    archive->WriteBool(thread->mWaiting);
    // 0x408ac0
    for (CTask* task = thread->mTaskTop; task; task = task->mNext) {
        archive->WriteBool(task->mOwned);
        archive->WritePointer(gpg::REF_MakeDynamic(task), task->mOwned ? gpg::kTrackOwned : gpg::kTrackUnowned, owner);
    }
    archive->WriteBool(false);
    RRef zero;
    archive->WritePointer(gpg::REF_MakeDynamic(static_cast<CTask*>(nullptr)), gpg::kTrackUnowned, &zero);
}

// ---------------------------------------------------------------------------------------------------------------
// CTaskStage (type object 0x18cb1a0, vtable 0x133aad0; serializer helper 0x18cb18c)

RRef* StageNew(RRef* out) { *out = REF_Make(new CTaskStage); return out; }                          // 0x409c80
void StageDelete(void* p) { delete static_cast<CTaskStage*>(p); }                                   // 0x409cd0
RRef* StageConstruct(RRef* out, void* place) {                                                      // 0x409cf0
    CTaskStage* p = place ? new (place) CTaskStage : nullptr;
    *out = REF_Make(p);
    return out;
}
void StageDestroy(void* p) { static_cast<CTaskStage*>(p)->~CTaskStage(); }                          // 0x409d40

class CTaskStageTypeInfo : public RType {
public:
    CTaskStageTypeInfo() { gpg::RTYPE_Register(&typeid(CTaskStage), this, ".?AVCTaskStage@Moho@@"); }                        // 0x408bb0
    const char* GetName() const override { return "CTaskStage"; }                                   // 0x408c40
    void Init() override {                                                                          // 0x408c10
        mSize = static_cast<int>(sizeof(CTaskStage));
        mFuncs[0] = reinterpret_cast<void*>(&StageNew);
        mFuncs[3] = reinterpret_cast<void*>(&StageConstruct);
        mFuncs[2] = reinterpret_cast<void*>(&StageDelete);
        mFuncs[5] = reinterpret_cast<void*>(&StageDestroy);
        Finish();
    }
};
void StageLoad(ReadArchive* archive, void* object, int, RRef*) {                                    // 0x408ff0 + 0x4091b0
    CTaskStage* stage = static_cast<CTaskStage*>(object);
    archive->ReadBool(&stage->mUnk10);
    for (;;) {
        RRef owner;
        CTaskThread* thread = ReadOwned<CTaskThread>(archive, &owner);
        if (!thread) break;
        thread->MoveToTailOf(&stage->mRunning);
    }
    for (;;) {
        RRef owner;
        CTaskThread* thread = ReadOwned<CTaskThread>(archive, &owner);
        if (!thread) break;
        thread->MoveToTailOf(&stage->mWaiting);
    }
}
void StageSaveList(WriteArchive* archive, DListNode* head) {
    for (DListNode* node = head->mNext; node != head; node = node->mNext) {
        RRef owner;
        archive->WritePointer(REF_Make(static_cast<CTaskThread*>(node)), gpg::kTrackOwned, &owner);
    }
    // The end mark is a null reference of the type "CTaskThread*" (0x40a780), written as owned.
    RRef owner;
    archive->WritePointer(RPointerType<CTaskThread>::MakeRef(nullptr), gpg::kTrackOwned, &owner);
}
void StageSave(WriteArchive* archive, void* object, int, RRef*) {                                   // 0x409020 + 0x4090e0
    CTaskStage* stage = static_cast<CTaskStage*>(object);
    archive->WriteBool(stage->mUnk10);
    StageSaveList(archive, &stage->mRunning);
    StageSaveList(archive, &stage->mWaiting);
}

} // namespace

void TASK_RegisterReflection() {
    // The order of the original's static initialisers.
    static STaskEventLinkageTypeInfo sLinkageType;
    static SerSaveLoadHelper<STaskEventLinkage> sLinkageSerializer(&LinkageLoad, &LinkageSave);
    static CTaskEventTypeInfo sEventType;
    static SerSaveLoadHelper<CTaskEvent> sEventSerializer(&EventLoad, &EventSave);
    static RWeakPtrType<STaskEventLinkage> sWeakLinkageType(".?AV?$WeakPtr@USTaskEventLinkage@Moho@@@Moho@@");
    static CTaskTypeInfo sTaskType;
    static SerSaveLoadHelper<CTask> sTaskSerializer(&TaskLoad, &TaskSave);
    static CTaskThreadTypeInfo sThreadType;
    static SerConstructHelper<CTaskThread> sThreadConstruct(&ThreadConstruct, &ThreadDelete);
    static SerSaveLoadHelper<CTaskThread> sThreadSerializer(&ThreadLoad, &ThreadSave);
    static SerSaveLoadHelper<CTaskStage> sStageSerializer(&StageLoad, &StageSave);
    static CTaskStageTypeInfo sStageType;
    static RWeakPtrType<CTaskThread> sWeakThreadType(".?AV?$WeakPtr@VCTaskThread@Moho@@@Moho@@");
}

} // namespace Moho
