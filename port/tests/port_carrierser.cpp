#include "../src/moho/CommandActionReflect.h"
#include "../src/moho/CommandCarrierLand.h"
#include "../src/moho/CommandCarrierLaunch.h"
#include "../src/moho/CommandCarrierRetrieve.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "carrierser_fixture.h"
#include <cstring>
#include <type_traits>

namespace carrierser {
using namespace Moho;
using namespace gpg;

struct Transport : IAiTransport {
    unsigned resets=0;
    bool IsTeleporter() const override { return false; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool) override { return {}; }
    bool CanLoad(const RUnitBlueprint*) const override { return false; }
    void ResetPickup() override { ++resets; }
    bool Teleport(Vector3) override { return false; }
};

struct Native {
    Sim sim;
    Transport transport;
    Unit owner{&sim},passengers[crew];
    EAiResult result=AIRESULT_Unknown;
    Native() {
        owner.mTransport=&transport;
        for (auto& u:passengers) u.mSim=&sim;
    }
    ~Native() { owner.mTransport=nullptr; }
    static void Init() {
        COMMAND_RegisterCarrierTasks();
        SER_RunHelpers();
        bptest::Describe<CUnitCarrierRetrieve>();
        bptest::Describe<CUnitCarrierLand>();
        bptest::Describe<CUnitCarrierLaunch>();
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
        for (auto& u:passengers) root(REF_Make(&u));
    }
    template<class Task> void Test(FILE* file,U n,bool read) {
        constexpr bool land=std::is_same_v<Task,CUnitCarrierLand>;
        constexpr bool launch=std::is_same_v<Task,CUnitCarrierLaunch>;
        auto* type=RTYPE_Of<Task>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        alignas(Task) unsigned char buf[sizeof(Task)];
        RRef ref{};
        if (n&1) ref=type->NewRef();
        else {
            std::memset(buf,n&8?0x55:0xaa,sizeof(buf));
            reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
            Check(ref.mObj==buf);
        }
        Check(ref.mObj && ref.mType==type && REF_UpcastStatic(ref,RTYPE_Of<CCommandTask>()).mObj==ref.mObj);
        auto& t=*static_cast<Task*>(ref.mObj);
        Check(!t.mUnit && !t.mResultOut);
        if constexpr (land) {
            Check(!t.mCarrier.Get() && !t.mBoarded && !t.mDelay && !t.mHeight);
            Check(Same(t.mPoint,{}) && Same(t.mDirection,{}) && Same(t.mApproach,{}));
        } else {
            Check(t.mRemaining.Link().Empty() && t.mRemaining.mMembers.empty());
            if constexpr (launch) {
                NavigationGoal empty{};
                Check(!t.mSelected && !std::memcmp(&t.mGoal,&empty,sizeof(empty)));
            } else Check(!t.mComplete);
        }
        auto fp=std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file);
        Unit* carrier=n&32?&passengers[n%crew]:nullptr;
        if (read) {
            BinaryReadArchive a(fp);
            Bind(a);
            if (n/3%3) type->mSerLoad(&a,&t,0,nullptr);
            else a.Read(type,&t,nullptr);
        } else {
            t.mUnit=n&2?&owner:nullptr;t.mSim=n&4?&sim:nullptr;t.mUnknown24=n%5;
            t.mResultOut=n&8?&result:nullptr;t.mResult=EAiResult(n/3%4);
            if constexpr (land) {
                t.mCarrier.Set(carrier);t.mBoarded=n&16;t.mDelay=Delay(n);t.mHeight=Component(n,0);
                t.mPoint=Vector(n,1);t.mDirection=Vector(n,4);t.mApproach=Vector(n,7);
            } else {
                if constexpr (launch) { t.mSelected=n&16;t.mGoal=Goal(n); }
                else t.mComplete=n&16;
                t.mRemaining.mMembers.resize(Count(n),nullptr);
                for (U i=0;i<Count(n);++i) t.mRemaining.mMembers[i]=&passengers[Index(n,i)];
            }
            BinaryWriteArchive a(fp);
            Bind(a);
            if (n/3%3) type->mSerSave(&a,&t,0,nullptr);
            else a.Write(type,&t,nullptr);
        }
        Check(t.mUnit==(n&2?&owner:nullptr) && t.mSim==(n&4?&sim:nullptr) && t.mUnknown24==int(n%5));
        Check(t.mResultOut==(n&8?&result:nullptr) && t.mResult==EAiResult(n/3%4));
        if constexpr (land) {
            Check(t.mCarrier.Get()==carrier && t.mBoarded==bool(n&16) && t.mDelay==Delay(n));
            Check(floats::Bits(t.mHeight)==floats::Bits(Component(n,0)));
            Check(Same(t.mPoint,Vector(n,1)) && Same(t.mDirection,Vector(n,4)) && Same(t.mApproach,Vector(n,7)));
            // Do not change flight layers while checking the serialized approach.
            t.mBoarded=true;
        } else {
            if constexpr (launch) {
                auto goal=Goal(n);
                Check(t.mSelected==bool(n&16) && !std::memcmp(&goal,&t.mGoal,sizeof(goal)));
            } else Check(t.mComplete==bool(n&16));
            Check(t.mRemaining.Link().Empty() && t.mRemaining.mMembers.size()==Count(n));
            for (U i=0;i<Count(n);++i) Check(t.mRemaining.mMembers[i]==&passengers[Index(n,i)]);
        }
        t.mUnit=&owner;t.mResultOut=&result;result=AIRESULT_Unknown;transport.resets=0;
        if (n&1) ref.Delete();
        else reinterpret_cast<Destroy>(type->mFuncs[5])(&t);
        Check(result==(launch?AIRESULT_Unknown:land || (n&16)?AIRESULT_Success:AIRESULT_Fail));
        Check(transport.resets==unsigned(!land && !launch));
        for (auto& u:passengers) Check(!u.IUnit::mWeakHead);
    }
    void Run(FILE* file,U n,bool read) {
        if (n%3==0) Test<CUnitCarrierRetrieve>(file,n,read);
        if (n%3==1) Test<CUnitCarrierLand>(file,n,read);
        if (n%3==2) Test<CUnitCarrierLaunch>(file,n,read);
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace carrierser
int main(int argc,char** argv) {
    return carrierser::Cases<carrierser::Native>(argc,argv,"carrierser64.tmp");
}
