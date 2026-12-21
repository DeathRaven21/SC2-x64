#include "../src/moho/CommandActionReflect.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandFerry.h"
#include "../src/moho/CommandWaitForFerry.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "ferryser_fixture.h"
#include <cstring>
#include <type_traits>

namespace ferryser {
using namespace Moho;
using namespace gpg;

struct Native {
    Sim sim;
    Unit owner{&sim},units[3];
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    static void Init() {
        COMMAND_RegisterFerryTasks();
        SER_RunHelpers();
        bptest::Describe<CUnitFerryTask>();
        bptest::Describe<CUnitWaitForFerryTask>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    static NavigationGoal Goal(U n) {
        NavigationGoal g{{int(Cell(n,0)),int(Cell(n,1)),int(Cell(n,2)),int(Cell(n,3))},
                         {int(Cell(n,4)),int(Cell(n,5)),int(Cell(n,6)),int(Cell(n,7))}};
        g.layer=ELayer(Cell(n,8));
        return g;
    }
    Unit* Link(U n,U j) {
        auto i=Index(n,j);
        return i?&units[i-1]:nullptr;
    }
    template<class Archive> void Bind(Archive& a) {
        auto root=[&](RRef ref) {
            if constexpr (std::is_same_v<Archive,BinaryWriteArchive>) a.PreRegisterOwned(ref);
            else a.PreRegister(ref);
        };
        root(REF_Make(&owner));root(REF_Make(&sim));root(REF_Make(&parent));root(REF_Make(&result));
        for (auto& u:units) root(REF_Make(&u));
    }
    template<class Task> void Test(FILE* file,U n,bool read) {
        constexpr bool ferry=std::is_same_v<Task,CUnitFerryTask>;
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
        Check(!t.mParent && !t.mBeacon.Get());
        Vector3 v{Coordinate(n,0),Coordinate(n,1),Coordinate(n,2)};
        auto goal=Goal(n);
        if constexpr (ferry) {
            Vector3 zero{};
            Check(!t.mIndex && !t.mFollowing && !t.mGuarded.Get() && !t.mFactory.Get());
            Check(!std::memcmp(&zero,&t.mStart,sizeof(zero)));
        } else {
            NavigationGoal zero{};
            Check(!std::memcmp(&zero,&t.mGoal,sizeof(zero)));
        }
        if (read) {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            Bind(a);
            if (n/2%3) type->mSerLoad(&a,&t,0,nullptr);
            else a.Read(type,&t,nullptr);
        } else {
            t.mUnit=n&4?&owner:nullptr;t.mSim=n&8?&sim:nullptr;t.mUnknown24=int(n%5);
            t.mResultOut=n&16?&result:nullptr;t.mResult=EAiResult(n/3%4);
            t.mParent=n&32?&parent:nullptr;
            if constexpr (ferry) {
                t.mIndex=Waypoint(n);t.mFollowing=n&64;t.mStart=v;
                t.mGuarded.Set(Link(n,0));t.mFactory.Set(Link(n,1));
            } else t.mGoal=goal;
            t.mBeacon.Set(Link(n,2));
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            Bind(a);
            if (n/2%3) type->mSerSave(&a,&t,0,nullptr);
            else a.Write(type,&t,nullptr);
        }
        Check(t.mUnit==(n&4?&owner:nullptr) && t.mSim==(n&8?&sim:nullptr) && t.mUnknown24==int(n%5));
        Check(t.mResultOut==(n&16?&result:nullptr) && t.mResult==EAiResult(n/3%4));
        Check(t.mParent==(n&32?&parent:nullptr) && t.mBeacon.Get()==Link(n,2));
        if constexpr (ferry) {
            Check(t.mIndex==Waypoint(n) && t.mFollowing==bool(n&64));
            Check(!std::memcmp(&t.mStart,&v,sizeof(v)));
            Check(t.mGuarded.Get()==Link(n,0) && t.mFactory.Get()==Link(n,1));
        } else Check(!std::memcmp(&goal,&t.mGoal,sizeof(goal)));
        t.mUnit=&owner;
        owner.mUnitVariable.mUnknown20=0x200600020LL;
        if (n&2) ref.Delete();
        else reinterpret_cast<Destroy>(type->mFuncs[5])(&t);
        Check(owner.mUnitVariable.mUnknown20==(ferry?0x400020LL:0x200200020LL));
    }
    void Run(FILE* file,U n,bool read) {
        if (n&1) Test<CUnitWaitForFerryTask>(file,n,read);
        else Test<CUnitFerryTask>(file,n,read);
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace ferryser
int main(int argc,char** argv) {
    return ferryser::Cases<ferryser::Native>(argc,argv,"ferryser64.tmp");
}
