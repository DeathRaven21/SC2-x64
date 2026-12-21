#include "../src/moho/CommandTransportReflect.h"
#include "../src/moho/CommandLoadUnits.h"
#include "../src/moho/CommandUnloadUnits.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/Unit.h"
#include "gpg/Archive.h"
#include "blueprint_types.h"
#include "carrierser_fixture.h"
#include <cstring>
#include <type_traits>

namespace cargoser {
using namespace carrierser;
using namespace Moho;
using namespace gpg;

using Candidate=CUnitLoadUnits::Candidate;
struct Native {
    Sim sim;
    CUnitCommand cmd;
    Unit owner{&sim},passengers[crew];
    EAiResult result=AIRESULT_Unknown;
    Native() {
        for (auto& u:passengers) u.mSim=&sim;
    }
    static void Init() {
        COMMAND_RegisterTransportTasks();
        SER_RunHelpers();
        bptest::Describe<Candidate>();
        bptest::Describe<std::vector<Candidate>>();
        bptest::Describe<CUnitLoadUnits>();
        bptest::Describe<CUnitUnloadUnits>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    static NavigationGoal Goal(U n) {
        NavigationGoal g{{int(Cell(n,0)),int(Cell(n,1)),int(Cell(n,2)),int(Cell(n,3))},
                         {int(Cell(n,4)),int(Cell(n,5)),int(Cell(n,6)),int(Cell(n,7))}};
        g.layer=ELayer(Cell(n,8));
        return g;
    }
    static Vector3 Vector(U n,U i) { return {Component(n,i),Component(n,i+1),Component(n,i+2)}; }
    static bool Same(const Vector3& a,const Vector3& b) {
        return !std::memcmp(&a,&b,sizeof(a));
    }
    template<class Archive> void Bind(Archive& a) {
        auto root=[&](RRef ref) {
            if constexpr (std::is_same_v<Archive,BinaryWriteArchive>) a.PreRegisterOwned(ref);
            else a.PreRegister(ref);
        };
        root(REF_Make(&owner));root(REF_Make(&sim));root(REF_Make(&result));
        root(REF_Make(&cmd));
        for (auto& u:passengers) root(REF_Make(&u));
    }
    void Members(UnitSet& set,U n,bool write) {
        if (write) {
            set.mMembers.resize(Count(n),nullptr);
            for (U i=0;i<Count(n);++i) set.mMembers[i]=&passengers[Index(n,i)];
        }
        Check(set.Link().Empty() && set.mMembers.size()==Count(n));
        for (U i=0;i<Count(n);++i) Check(set.mMembers[i]==&passengers[Index(n,i)]);
    }
    void Selected(std::vector<Candidate>& v,U n,bool write) {
        auto* index=RTYPE_Of<std::vector<Candidate>>()->IsIndexed();
        if (write) index->SetCount(&v,n%13);
        Check(index->GetCount(&v)==int(n%13));
        if (write) bptest::Lexical(RTYPE_Of<std::vector<Candidate>>(),&v);
        for (U i=0;i<n%13;++i) {
            auto ref=index->SubscriptIndex(&v,int(i));
            auto* unit=(n+i)%5?&passengers[Index(n,i)]:nullptr;
            Check(ref.mObj==&v[i] && ref.mType==RTYPE_Of<Candidate>());
            if (write) {
                v[i].unit.Set(unit);
                v[i].distanceSquared=Component(n,i);
            }
            Check(v[i].unit.Get()==unit && floats::Bits(v[i].distanceSquared)==floats::Bits(Component(n,i)));
        }
    }
    template<class Task> void Test(FILE* file,U n,bool read) {
        constexpr bool unload=std::is_same_v<Task,CUnitUnloadUnits>;
        auto* type=RTYPE_Of<Task>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        alignas(Task) unsigned char buf[sizeof(Task)];
        RRef ref{};
        if (n&2) ref=type->NewRef();
        else {
            std::memset(buf,n&8?0x55:0xaa,sizeof(buf));
            reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
            Check(ref.mObj==buf);
        }
        Check(ref.mObj && ref.mType==type && REF_UpcastStatic(ref,RTYPE_Of<CCommandTask>()).mObj==ref.mObj);
        auto& t=*static_cast<Task*>(ref.mObj);
        Check(!t.mUnit && !t.mResultOut);
        if constexpr (unload) {
            NavigationGoal empty{};
            Check(!t.mRestricted && !t.mCommand.Get() && !std::memcmp(&t.mGoal,&empty,sizeof(empty)));
            Check(t.mRequested.mMembers.empty() && t.mSelected.mMembers.empty());
        } else {
            Check(t.mSelected.empty() && t.mRemaining.mMembers.empty() && Same(t.mCenter,{}));
            Check(!t.mLoading && !t.mInitialCargo && !t.mTicks && !t.mTeleporter && !t.mComplete);
        }
        auto fp=std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file);
        if (read) {
            BinaryReadArchive a(fp);
            Bind(a);
            if (n/3%3) type->mSerLoad(&a,&t,0,nullptr);
            else a.Read(type,&t,nullptr);
        } else {
            t.mUnit=n&2?&owner:nullptr;t.mSim=n&4?&sim:nullptr;t.mUnknown24=n%5;
            t.mResultOut=n&8?&result:nullptr;t.mResult=EAiResult(n/3%4);
            if constexpr (unload) {
                t.mGoal=Goal(n);t.mRestricted=n&16;t.mCommand.Set(n&32?&cmd:nullptr);
                Members(t.mRequested,n,true);Members(t.mSelected,n+11,true);
            } else {
                Selected(t.mSelected,n,true);Members(t.mRemaining,n,true);
                t.mCenter=Vector(n,0);t.mLoading=n%13;t.mInitialCargo=n%7;t.mTicks=Delay(n);
                t.mTeleporter=n&16;t.mComplete=n&32;
            }
            BinaryWriteArchive a(fp);
            Bind(a);
            if (n/3%3) type->mSerSave(&a,&t,0,nullptr);
            else a.Write(type,&t,nullptr);
        }
        Check(t.mUnit==(n&2?&owner:nullptr) && t.mSim==(n&4?&sim:nullptr));
        Check(t.mUnknown24==int(unload && read && n%5==2?1:n%5));
        Check(t.mResultOut==(n&8?&result:nullptr) && t.mResult==EAiResult(n/3%4));
        if constexpr (unload) {
            auto goal=Goal(n);
            Check(t.mRestricted==bool(n&16) && !std::memcmp(&goal,&t.mGoal,sizeof(goal)));
            Check(t.mCommand.Get()==(n&32?&cmd:nullptr));
            Members(t.mRequested,n,false);Members(t.mSelected,n+11,false);
        } else {
            Selected(t.mSelected,n,false);Members(t.mRemaining,n,false);
            Check(Same(t.mCenter,Vector(n,0)) && t.mLoading==int(n%13));
            Check(t.mInitialCargo==int(n%7) && t.mTicks==Delay(n));
            Check(t.mTeleporter==bool(n&16) && t.mComplete==bool(n&32));
        }
        t.mUnit=&owner;t.mResultOut=&result;result=AIRESULT_Unknown;
        if (n&2) ref.Delete();
        else reinterpret_cast<Destroy>(type->mFuncs[5])(&t);
        Check(!cmd.mWeakHead && result==(unload?AIRESULT_Unknown:(n&32)?AIRESULT_Success:AIRESULT_Fail));
        for (auto& u:passengers) Check(!u.IUnit::mWeakHead);
    }
    void Run(FILE* file,U n,bool read) {
        if (n&1) Test<CUnitUnloadUnits>(file,n,read);
        else Test<CUnitLoadUnits>(file,n,read);
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace cargoser
int main(int argc,char** argv) {
    return cargoser::Cases<cargoser::Native>(argc,argv,"cargoser64.tmp");
}
