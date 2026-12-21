#include "transportevents_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/Unit.h"
#include "../src/moho/AiTransportEvents.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/ArchiveFields.h"

namespace transportevents {
using namespace Moho;
using namespace gpg;
using Channel=Broadcaster<EAiTransportEvent>;
using Entry=Listener<EAiTransportEvent>;
struct Probe : Entry {
    void OnEvent(EAiTransportEvent) override { Check(false); }
};
struct Native {
    CAiTransportImpl c[2];
    Probe nodes[count];
    Native() {
        TRANSPORT_RegisterEvents();
        TRANSPORT_RegisterEvents();
        SER_RunHelpers();
        auto* event=static_cast<REnumType*>(bptest::Describe<EAiTransportEvent>());
        auto* iface=bptest::Describe<IAiTransport>();
        auto* channel=bptest::Describe<Channel>();
        auto* listener=bptest::Describe<Entry>();
        std::printf("%s",event->mPrefix);
        for (auto& e:event->mEnums) std::printf(" %s=%d",e.mName,e.mValue);
        std::puts("");
        Check(REF_UpcastStatic({static_cast<IAiTransport*>(c),iface},channel).mObj==static_cast<Channel*>(c));
        RTYPE_Register(&typeid(Probe),listener);
    }
    void Save(FILE* file,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto& n:nodes) a.PreRegisterOwned(REF_MakeDynamic<Entry>(&n));
        for (U j=0;j<N(i);++j) c[0].Subscribe(nodes[Index(i,j)]);
        auto value=static_cast<EAiTransportEvent>(Value(i));
        archive_fields::Field(a,value);
        if (i%4==3) archive_fields::Field<Channel>(a,c[0]);
        else archive_fields::Field<IAiTransport>(a,c[0]);
        archive_fields::TransferUnowned(a,c[0].First());
    }
    void Load(FILE* file,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto& n:nodes) a.PreRegister(REF_MakeDynamic<Entry>(&n));
        auto value=static_cast<EAiTransportEvent>(~Value(i));
        archive_fields::Field(a,value);
        Check(U(value)==Value(i));
        if (i%4==3) archive_fields::Field<Channel>(a,c[1]);
        else archive_fields::Field<IAiTransport>(a,c[1]);
        Entry* p=nodes;
        archive_fields::TransferUnowned(a,p);
        Check(p==c[1].First() && !c[0].First());
        for (U j=0;j<N(i);++j) {
            auto* first=c[1].First();
            Check(first==nodes+Index(i,j));
            first->Unsubscribe();
        }
        Check(!c[1].First());
    }
};
} // namespace transportevents
int main(int argc,char** argv) {
    return entityser::Run<transportevents::Native>(argc>1?std::atoi(argv[1]):1024);
}
