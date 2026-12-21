#include "dispatch_map.h"
#include "../src/moho/RWeakPtrType.h"
#include "dispatchtree_fixture.h"
#include <iterator>

namespace dispatchmap {
using namespace dispatch64;
static Task* decoded;
static unsigned next;
static RType *taskType,*mapType;
static RRef* NewTask(RRef* out) {
    Check(next<=slots);
    *out={decoded+next++,taskType};
    return out;
}
static void SaveTask(WriteArchive* a,void* p,int,RRef*) {
    a->WriteInt(static_cast<CCommandTask*>(p)->mUnknown24);
}
static void LoadTask(ReadArchive* a,void* p,int,RRef*) {
    a->ReadInt(&static_cast<CCommandTask*>(p)->mUnknown24);
}

struct Native {
    Task tasks[slots],restored[slots+1];
    CUnitCommand commands[slots];
    DispatchMap tree;
    Native() {
        for (U i=0;i<slots;++i) tasks[i].mUnknown24=i;
    }
    static void Init() {
        InitMap();
        mapType=bptest::Describe<DispatchMap>();
        taskType=RTYPE_Of<CCommandTask>();
        Check(!taskType->mFuncs[0] && !taskType->mSerLoadConstruct);
        taskType->mFuncs[0]=reinterpret_cast<void*>(NewTask);
        taskType->mSerLoad=LoadTask;
        taskType->mSerSave=SaveTask;
    }
    static void Finish() {}
    CCommandTask* Key(U i) { return i==slots ? nullptr:tasks+i; }
    CUnitCommand* Value(U i) { return i==slots ? nullptr:commands+i; }
    bool Add(U k,U v) { return tree.emplace(Key(k),Value(v)).second; }
    void Set(U k,U v) { tree[Key(k)]=Value(v); }
    U Size() { return U(tree.size()); }
    void Erase(U i,U j) {
        auto end=std::next(tree.begin(),j);
        Check(tree.erase(std::next(tree.begin(),i),end)==end);
    }
    void Trace() {
        bptest::Lexical(mapType,&tree);
        for (auto [task,command]:tree)
            Show(task ? U(task->mUnknown24):slots,command ? U(command-commands):slots);
    }
    void Save(FILE* f,U mode) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& c:commands) w.PreRegisterOwned(REF_MakeDynamic(&c));
        if (mode<2) for (auto& task:tasks) w.PreRegisterOwned(REF_MakeDynamic(&task));
        if (!mode) w.Write(mapType,&tree,nullptr);
        else if (mode==1) mapType->mSerSave(&w,&tree,1,nullptr);
        else SaveDispatchTasks(w,tree);
        RRef owner{};
        w.WritePointer(REF_MakeDynamic<CCommandTask>(nullptr),kTrackOwned,&owner);
        RWeakPtrType<CUnitCommand>::WriteTarget(&w,Value(1),&owner);
        w.WritePointer(RPointerType<CCommandTask>::MakeRef(nullptr),kTrackOwned,&owner);
        for (U i=0;i<2;++i) RWeakPtrType<CUnitCommand>::WriteTarget(&w,Value(1),&owner);
    }
    void Load(FILE* f,U mode) {
        next=0;
        decoded=restored;
        Erase(0,Size());
        if (mode<2) Add(4,2);
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& c:commands) r.PreRegister(REF_MakeDynamic(&c));
        if (mode<2) for (auto& task:tasks) r.PreRegister(REF_MakeDynamic(&task));
        if (!mode) r.Read(mapType,&tree,nullptr);
        else if (mode==1) mapType->mSerLoad(&r,&tree,1,nullptr);
        else LoadDispatchTasks(r,tree);
        RRef owner{};
        Check(!r.ReadPointer(&owner)->mObj);
        Check(RWeakPtrType<CUnitCommand>::ReadTarget(&r,&owner)==Value(1));
        CCommandTask* p=Key(0);
        Check(&ReadCommandTaskPointer(r,p,&owner)==&r && !p);
        for (U i=0;i<2;++i) Check(RWeakPtrType<CUnitCommand>::ReadTarget(&r,&owner)==Value(1));
    }
};
} // namespace dispatchmap

int main(int argc,char** argv) {
    return dispatchmap::Cases<dispatchmap::Native>(argc>1?std::atoi(argv[1]):256,"cmdtree64.tmp");
}
