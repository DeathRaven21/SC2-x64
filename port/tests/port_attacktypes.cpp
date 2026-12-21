#include "../src/moho/AttackerTypes.h"
#include "../src/moho/AiAttackerImpl.h"
#include "blueprint_types.h"
#include "formation_fixture.h"

namespace formation {
using namespace Moho;
using namespace gpg;
using Channel=Broadcaster<EAiAttackerEvent>;
using ListenerBase=Listener<EAiAttackerEvent>;
struct Entry : ListenerBase { void OnEvent(EAiAttackerEvent) override {} };
static RType *event,*channel,*listener,*base,*concrete;

struct Native {
    CAiAttackerImpl owners[3];
    Entry entries[count];
    U seq=0;
    Native() {
        auto& a=owners[0];
        auto ref=a.GetDerivedObjectRef();
        Check(ref.mObj==&a && ref.mType==concrete && a.GetClass()==concrete);
        Check(REF_UpcastStatic(ref,base).mObj==static_cast<IAiAttacker*>(&a));
        Check(REF_UpcastStatic(ref,channel).mObj==static_cast<Channel*>(&a));
        Check(REF_UpcastStatic(ref,RTYPE_Of<CScriptObject>()).mObj==static_cast<CScriptObject*>(&a));
    }
    static void Init() {
        ATTACKER_RegisterTypes();
        SER_RunHelpers();
        event=bptest::Describe<EAiAttackerEvent>();
        channel=bptest::Describe<Channel>();
        listener=bptest::Describe<ListenerBase>();
        base=bptest::Describe<IAiAttacker>();
        concrete=bptest::Describe<CAiAttackerImpl>();
        auto* t=static_cast<REnumType*>(event);
        std::printf("%s",t->mPrefix);
        for (auto& e:t->mEnums) Name(e.mName,e.mValue);
        std::puts("");
        RTYPE_Register(&typeid(Entry),listener);
    }
    static void Finish() {}
    void Add(U queue,U slot) { owners[queue].Subscribe(entries[slot]);seq=seq*13+slot+1; }
    void Remove(U slot) { entries[slot].Unsubscribe(); }
    void Trace() {
        for (auto& q:owners) {
            std::putchar('[');
            U n=0;
            for (auto* p=q.First();p;p=q.Next(*p)) {
                Check(++n<=count && p->Subscribed());
                U j=0;
                while (j<count && &entries[j]!=p) ++j;
                Check(j<count);Show(j);
            }
            std::putchar(']');
        }
    }
    EAiAttackerEvent value{};
    void Save(FILE* f,U mode) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& entry:entries) a.PreRegisterOwned(REF_Make(static_cast<ListenerBase*>(&entry)));
        a.PreRegisterOwned(REF_Make(&owners[0]));
        value=EAiAttackerEvent(int(seq));
        a.Write(event,&value,nullptr);
        IAiAttacker* obj=&owners[0];
        if (mode==0) a.Write(base,obj,nullptr);
        if (mode==1) base->mSerSave(&a,obj,0,nullptr);
        if (mode==2) channel->mSerSave(&a,static_cast<Channel*>(obj),1,nullptr);
        RRef owner{};
        WriteAttacker(a,obj,&owner);
        WriteAttacker(a,nullptr,&owner);
    }
    void Load(FILE* f,U mode) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& entry:entries) a.PreRegister(REF_Make(static_cast<ListenerBase*>(&entry)));
        a.PreRegister(REF_Make(&owners[0]));
        EAiAttackerEvent result{};
        a.Read(event,&result,nullptr);Check(result==value);
        IAiAttacker* obj=&owners[2];
        if (mode==0) a.Read(base,obj,nullptr);
        if (mode==1) base->mSerLoad(&a,obj,0,nullptr);
        if (mode==2) channel->mSerLoad(&a,static_cast<Channel*>(obj),1,nullptr);
        RRef owner{};
        IAiAttacker* out=nullptr;
        ReadAttacker(a,out,&owner);Check(out==&owners[0]);
        ReadAttacker(a,out,&owner);Check(!out);
    }
};
} // namespace formation
int main(int argc,char** argv) {
    return formation::Cases<formation::Native>(argc>1?std::atoi(argv[1]):512,"attacktypes64.tmp");
}
