#include "../src/moho/Formation.h"
#include "../src/moho/BlueprintType.h"
#include "blueprint_types.h"
#include "formation_fixture.h"

namespace formation {
using namespace Moho;
using namespace gpg;
using Entry=Listener<EFormationdStatus>;
using Channel=Broadcaster<EFormationdStatus>;
static RType *instance,*channel,*listener;
struct Direct : Entry { void OnEvent(EFormationdStatus) override {} };
struct Primary { virtual ~Primary()=default; };
struct Derived : Primary,Entry { void OnEvent(EFormationdStatus) override {} };

struct Native {
    IFormationInstance queues[3];
    Direct direct[count];
    Derived derived[count];
    Entry* entries[count];
    RRef refs[count];
    Native() {
        for (U i=0;i<count;++i) {
            auto* p=entries[i]=(i%2) ? static_cast<Entry*>(&derived[i]) : static_cast<Entry*>(&direct[i]);
            refs[i]=REF_MakeDynamic(p);
            Check(refs[i].mObj==((i%2) ? static_cast<void*>(&derived[i]):static_cast<void*>(&direct[i])));
            Check(refs[i].mType==((i%2) ? RTYPE_Of<Derived>():listener));
        }
    }
    static void Init() {
        FORMATION_RegisterReflection();
        SER_RunHelpers();
        auto* status=static_cast<REnumType*>(bptest::Describe<EFormationdStatus>());
        instance=bptest::Describe<IFormationInstance>();
        channel=bptest::Describe<Channel>();
        listener=bptest::Describe<Entry>();
        std::printf("%s",status->mPrefix);
        for (auto& e:status->mEnums) Name(e.mName,e.mValue);
        std::puts("");
        RTYPE_Register(&typeid(Direct),listener);
        static BlueprintType<Derived> type("MoveFixture",".?AVCUnitMoveTask@Moho@@",[](auto& t) {
            Derived sample;
            auto* b=static_cast<Entry*>(&sample);
            int offset=int(reinterpret_cast<char*>(b)-reinterpret_cast<char*>(&sample));
            Check(offset!=0);
            t.AddBase({listener->GetName(),listener,offset});
        });
    }
    static void Finish() {}
    void Add(U queue,U slot) { queues[queue].Subscribe(*entries[slot]); }
    void Remove(U slot) { entries[slot]->Unsubscribe(); }
    void Trace() {
        for (auto& q:queues) {
            std::putchar('[');
            U n=0;
            for (auto* p=q.First();p;p=q.Next(*p)) {
                Check(++n<=count && p->Subscribed());
                U j=0;
                while (j<count && entries[j]!=p) ++j;
                Check(j<count);
                Show(j);
            }
            std::putchar(']');
        }
    }
    void Save(FILE* f,U mode) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& ref:refs) w.PreRegisterOwned(ref);
        if (mode==0) w.Write(instance,&queues[0],nullptr);
        if (mode==1) instance->mSerSave(&w,&queues[0],0,nullptr);
        if (mode==2) channel->mSerSave(&w,static_cast<Channel*>(&queues[0]),1,nullptr);
    }
    void Load(FILE* f,U mode) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& ref:refs) r.PreRegister(ref);
        if (mode==0) r.Read(instance,&queues[2],nullptr);
        if (mode==1) instance->mSerLoad(&r,&queues[2],0,nullptr);
        if (mode==2) channel->mSerLoad(&r,static_cast<Channel*>(&queues[2]),1,nullptr);
    }
};
} // namespace formation
int main(int argc,char** argv) {
    return formation::Cases<formation::Native>(argc>1?std::atoi(argv[1]):256,"formation64.tmp");
}
