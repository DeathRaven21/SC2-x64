#include "../src/moho/AiBuilderReflect.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/BuilderArm.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "builderser_fixture.h"
#include <algorithm>

namespace builderser {
using namespace Moho;
using namespace gpg;
static RType* type;

template<class T> void Construct(RType* t) {
    auto ref=t->NewRef();
    Check(ref.mObj && ref.mType==t);
    ref.Delete();
    alignas(T) unsigned char buffer[sizeof(T)]{};
    using Place=RRef*(*)(RRef*,void*);
    reinterpret_cast<Place>(t->mFuncs[3])(&ref,buffer);
    Check(ref.mObj==buffer && ref.mType==t);
    reinterpret_cast<void(*)(void*)>(t->mFuncs[5])(buffer);
}
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native {
    Unit owner;
    CUnitCommand cmd;
    Rules rules;
    RUnitBlueprint bp{"site",&rules};
    CBuilderArmManipulator* arms[count]{};
    static void Storage() {
        CUnitCommand command;
        CUnitCommandList links(5);
        links[0].Set(&command);
        std::copy_n(links.begin(),2,links.begin()+2);
        links[0].Set(nullptr);
        Check(links[2].Get()==&command);
        links.clear();
        auto check=[](auto* a,auto* b) {
            std::vector<decltype(a)> p;
            p.reserve(8);
            p.insert(p.end(),5,a);
            p.insert(p.begin()+2,2,b);
            Check(p[2]==b && p[3]==b && p[6]==a);
            p.erase(p.begin()+1,p.begin()+3);
            Check(p.size()==5 && p[1]==b && p[2]==a);
        };
        CAcquireRepairTargetTask tasks[2];
        CBuilderArmManipulator manip[2];
        check(tasks,tasks+1);check(manip,manip+1);
    }
    static void Init() {
        BUILDER_RegisterReflection();
        BUILDER_RegisterReflection();
        SER_RunHelpers();
        Storage();
        bptest::Describe<IAiBuilder>();
        type=bptest::Describe<CAiBuilderImpl>();
        Construct<LAiBuilderImpl>(bptest::Describe<LAiBuilderImpl>());
        Construct<CAcquireRepairTargetTask>(bptest::Describe<CAcquireRepairTargetTask>());
        Check(type->mSerLoadConstruct && !type->mSerSaveConstructArgs);
    }
    static void Finish() {
        Check(!CAcquireRepairTargetTask::InstanceCount() && !LAiBuilderImpl::InstanceCount());
    }
    static CAiBuilderImpl* Make() {
        SerConstructResult result;
        type->mSerLoadConstruct(nullptr,0,nullptr,&result);
        Check(result.mState==kTrackUnowned && result.mType==type && result.mLoadFields);
        return static_cast<CAiBuilderImpl*>(result.mObj);
    }
    template<class Archive> void Bind(Archive& a,const Sample& s,CAiBuilderImpl* builder) {
        auto bind=[&](auto* p) {
            if constexpr (std::is_base_of_v<ReadArchive,Archive>) a.PreRegister(REF_MakeDynamic(p));
            else a.PreRegisterOwned(REF_MakeDynamic(p));
        };
        bind(&owner);bind(&cmd);bind(&bp);
        for (U i=0;i<s.Arms();++i) {
            arms[i]=nullptr;
            if (s.Bit(10+i)) bind(arms[i]=new CBuilderArmManipulator);
        }
        if (s.Mode()) bind(builder);
    }
    void Aliases(WriteArchive& a,CAiBuilderImpl* b,const Sample& s) {
        RRef empty{};
        for (int i=0;i<4;++i) a.WritePointer(REF_MakeDynamic(b),kTrackUnowned,&empty);
        for (int i=0;i<3;++i) a.WritePointer(REF_MakeDynamic(&owner),kTrackUnowned,&empty);
        CAcquireRepairTargetTask extra;
        extra.mBuilder=b;
        auto* t=s.Bit(30)?&extra:nullptr;
        auto* arm=s.Arms()?arms[0]:nullptr;
        a.WritePointer(REF_MakeDynamic(t),kTrackOwned,&empty);
        a.WritePointer(REF_MakeDynamic(arm),kTrackUnowned,&empty);
    }
    void Aliases(ReadArchive& a,CAiBuilderImpl* b,const Sample& s) {
        RRef empty{};
        for (int i=0;i<4;++i) Check(a.ReadPointer(&empty)->mObj==b);
        for (int i=0;i<3;++i) Check(a.ReadPointer(&empty)->mObj==&owner);
        auto* task=a.ReadPointer(&empty);
        Check(bool(task->mObj)==s.Bit(30));
        if (task->mObj) {
            task->mState=kTrackOwned;
            auto* t=static_cast<CAcquireRepairTargetTask*>(task->mObj);
            Check(t->mBuilder==b);
            delete t;
        }
        Check(a.ReadPointer(&empty)->mObj==(s.Arms()?arms[0]:nullptr));
    }
    void Save(FILE* file,const Sample& s) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        auto* b=Make();
        Bind(a,s,b);
        if (s.Bit(0)) b->mUnit=&owner;
        b->mEnabled=s.Bit(1);
        b->mArmReady=s.Bit(2);
        b->mBuildPosition={s.Coord(0),s.Coord(1),s.Coord(2)};
        if (s.Site()) b->SetSite({3,7},&bp);
        if (s.Command()) b->Insert(cmd);
        b->mDirty=false;
        for (U i=0;i<s.Arms();++i) b->mArms.emplace_back(arms[i]);
        for (U i=0;i<s.Repairs();++i) {
            CAcquireRepairTargetTask* task=nullptr;
            if (s.Bit(15+i)) {
                task=new CAcquireRepairTargetTask;
                task->mUnit=s.Bit(i)?&owner:nullptr;
                task->mBuilder=s.Bit(5+i)?b:nullptr;
                task->mReclaiming=s.Bit(25+i);
                if (s.Bit(20+i)) {
                    auto* thread=b->mStage.NewThread(task,false);
                    if (s.Bit(i+1)) thread->StartWaiting();
                }
            }
            b->mRepairTasks.push_back(task);
        }
        if (s.Driver()) b->mThread.Set(b->mStage.NewThread(new LAiBuilderImpl(b),true));
        if (!s.Mode()) {
            RRef empty{};
            a.WritePointer(REF_MakeDynamic(b),kTrackOwned,&empty);
        } else if (s.Mode()==1) a.Write(type,b,nullptr);
        else type->mSerSave(&a,b,0,nullptr);
        Aliases(a,b,s);
        RRef{b,type}.Delete();
        Check(cmd.mUnits.mMembers.empty());
    }
    void Load(FILE* file,const Sample& s) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        auto* b=s.Mode()?Make():nullptr;
        Bind(a,s,b);
        if (s.Command()) cmd.mUnits.Insert(&owner);
        if (!s.Mode()) {
            RRef empty{};
            auto* info=a.ReadPointer(&empty);
            Check(info && info->mType==type);
            info->mState=kTrackOwned;
            b=static_cast<CAiBuilderImpl*>(info->mObj);
        } else {
            b->mDirty=false;
            if (s.Mode()==3) {
                b->mRepairTasks.resize(count+2);
                b->mArms.resize(count+2);
            }
            if (s.Mode()==1) a.Read(type,b,nullptr);
            else type->mSerLoad(&a,b,0,nullptr);
        }
        Aliases(a,b,s);
        Show(b->mUnit==&owner); Show(b->mEnabled); Show(b->mArmReady); Show(b->mDirty);
        Check(b->mDirty && b->mBuildPosition.x==s.Coord(0) && b->mBuildPosition.y==s.Coord(1) &&
              b->mBuildPosition.z==s.Coord(2));
        Show(b->mSites.mEntries.size()); Show(b->mCommands.size());
        if (s.Site()) Check(b->mSites.mEntries.at(30007)==&bp);
        if (s.Command()) Check(b->At(0)==&cmd);
        Show(b->mRepairTasks.size()); Show(b->mArms.size());
        for (U i=0;i<s.Arms();++i) {
            auto* arm=b->mArms.at(i).Get();
            Check(arm==arms[i]);
            Show(bool(arm));
        }
        for (auto* t:b->mRepairTasks) {
            Show(bool(t));
            if (!t) continue;
            Show(t->mUnit==&owner); Show(t->mBuilder==b); Show(t->mReclaiming);
            Show(bool(t->mThread));
            if (t->mThread) {
                Check(t->mThread->mStage==&b->mStage && t->mThread->mTaskTop==t && !t->mOwned);
                Show(t->mThread->mWaiting);
            }
        }
        auto* thread=b->mThread.Get();
        Show(bool(thread));
        if (thread) {
            Check(thread->mStage==&b->mStage && thread->mTaskTop->mOwned);
            Check(static_cast<LAiBuilderImpl*>(thread->mTaskTop)->mBuilder==b);
        }
        RRef{b,type}.Delete();
        Check(cmd.mUnits.mMembers.empty());
    }
};
} // namespace builderser
int main(int argc,char** argv) { return builderser::Run<builderser::Native>(argc,argv,"builderser64.tmp"); }
