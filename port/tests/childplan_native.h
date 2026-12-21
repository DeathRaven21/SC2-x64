#pragma once
#include <array>
#include <cstddef>
#include "blueprint_types.h"
#include "rootplan_native.h"
#include "commandplan_fixture.h"
#include "../src/moho/Unit.h"

namespace commandplan {
using namespace gpg;
using namespace Moho;

struct DefaultBindings {
    template<class A> static void Bind(A&) {}
    static void Finish() {}
};
struct Slot {
    bool check;
    template<class T,class V> void operator()(T& field,V value) const {
        if (check) Require(field==value);
        else field=value;
    }
};
template<class Plans,class Bindings=DefaultBindings> struct Native {
    rootplan::Context context;
    Unit units[2];
    Sim sim;
    CPlatoon platoon;

    inline static std::array<RType*,Plans::Count> types;
    static RType* Type(U k) { return types.at(k); }
    static void Register() {
        PLATOON_RegisterTasks();
        SER_RunHelpers();
        types=Plans::Describe();
        for (U k=0;k<types.size();++k) {
            auto* t=Type(k);
            auto ref=t->NewRef();
            Require(ref.mType==t && ref.mObj);
            ref.Delete();
            alignas(std::max_align_t) unsigned char buffer[1024]{};
            Require(t->mSize>0 && size_t(t->mSize)<=sizeof buffer);
            reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3])(&ref,buffer);
            Require(ref.mObj==buffer && ref.mType==t);
            reinterpret_cast<void(*)(void*)>(t->mFuncs[5])(buffer);
        }
        Require(!PlatoonTask::InstanceCount());
    }
    static void Finish() { Bindings::Finish(); Require(!PlatoonTask::InstanceCount()); }
    template<class A> void Bind(A& a,CTaskStage& stage) {
        context.BindContext(a,stage);
        context.Bind(a,&sim);
        context.Bind(a,&platoon);
        for (auto& u:units) context.Bind(a,&u);
        Bindings::Bind(a);
    }
    Unit* Target(U n) { return n ? units+n-1:nullptr; }
    std::unique_ptr<PlatoonTask> New(Case d) {
        SerConstructResult result;
        auto* type=Type(d.Kind());
        if (type->mSerLoadConstruct) type->mSerLoadConstruct(nullptr,0,nullptr,&result);
        else result.SetUnowned(type->NewRef(),0);
        Require(result.mType==type && result.mState==kTrackUnowned);
        auto* task=static_cast<PlatoonTask*>(result.mObj);
        Require(task && !task->mThread && !task->mNext);
        return std::unique_ptr<PlatoonTask>(task);
    }
    void Fields(PlatoonTask& task,Case d,bool check) {
        Slot slot{check};
        auto link=[&](ScopedWeakPtr<Unit>& field,U i) {
            auto* target=Target(d.Unit(i));
            if (check) Require(field.Get()==target);
            else field.Set(target);
        };
        slot(task.mPlatoon,&platoon);
        slot(task.mSim,&sim);
        slot(task.mResult,EPlatoonResult(d.i+7));
        slot(task.mPhase,int(d.i%17));
        Plans::Fields(task,d,slot,link);
    }
    template<class A> void Transfer(A& a,CTaskStage& stage,std::unique_ptr<RootPlatoonTask>& root,
                                    PlatoonTask* direct,Case d) {
        Bind(a,stage);
        if (d.Direct()) {
            int version=int(d.Version(unsigned(Type(d.Kind())->mVersion)));
            if constexpr (std::is_same_v<A,BinaryReadArchive>)
                Type(d.Kind())->mSerLoad(&a,direct,version,nullptr);
            else Type(d.Kind())->mSerSave(&a,direct,version,nullptr);
        }
        if (!d.StageFirst()) archive_fields::TransferOwned(a,root);
        archive_fields::Field(a,stage);
        if (d.StageFirst()) archive_fields::TransferOwned(a,root);
    }
    void Write(FILE* file,U i) {
        Case d{i,U(Plans::Count)};
        CTaskStage stage;
        auto root=std::make_unique<RootPlatoonTask>();
        context.Fill(*root,stage,&platoon,&sim,d.Parent());
        auto child=New(d);
        Fields(*child,d,false);
        if (d.Direct()) child->mParentResult=&context.outside;
        else {
            child->mParentResult=&root->mResult;
            CTask::Attach(child.release(),root->mThread,true);
        }
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Transfer(a,stage,root,child.get(),d);
        Require(!a.mResets);
        stage.DestroyThreads();
    }
    void Read(FILE* file,U i) {
        Case d{i,U(Plans::Count)};
        CTaskStage stage;
        std::unique_ptr<RootPlatoonTask> root;
        auto child=d.Direct() ? New(d):nullptr;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Transfer(a,stage,root,child.get(),d);
        Require(root && root->mThread);
        auto* task=d.Direct() ? child.get():dynamic_cast<PlatoonTask*>(root->mThread->mTaskTop);
        Require(task && REF_MakeDynamic(task).mType==Type(d.Kind()));
        Fields(*task,d,true);
        if (d.Direct()) Require(task->mParentResult==&context.outside);
        else {
            Require(task->mOwned && task->mNext==root.get() && task->mParentResult==&root->mResult);
            root->RemoveTasksAbove();
        }
        context.Verify(*root,stage,&platoon,&sim,d.Parent());
        stage.DestroyThreads();
        child.reset();
        for (auto& unit:units) Require(!unit.IUnit::mWeakHead);
    }
};
} // namespace commandplan
