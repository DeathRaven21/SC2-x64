#include "../src/moho/NetConnector.h"
#include "gpg/RType.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace Moho;

void RegisterProtocol() {
    NET_RegisterProtocol();
    NET_RegisterProtocol();
    auto* t=gpg::RTYPE_Of<ENetProtocol>();
    auto* e=static_cast<const gpg::REnumType*>(t->IsEnumType());
    if (e!=t || gpg::RTYPE_FindNamed(t->GetName())!=t) std::abort();
    std::printf("%s %d %s",t->GetName(),int(t->mSize),e->mPrefix);
    for (auto& v:e->mEnums) std::printf(" %s=%d",v.mName,v.mValue);
    std::putchar('\n');
}

void CheckNull() {
    INetConnector* c=new CNetNullConnector;
    uint64_t id=0x123456789abcdef0ULL;
    uint32_t address=0x10203040;
    uint16_t port=0xabcd;
    CMessage m(2);
    std::printf("null %d %u",int(c->Protocol()),unsigned(c->LocalPort()));
    std::printf(" %d %d",c->Connect(id)!=nullptr,c->Connect(address,port)!=nullptr);
    std::printf(" %d %d",c->Pending(id),c->Pending(address,port));
    std::printf(" %d %d",c->Accept(id)!=nullptr,c->Accept(address,port)!=nullptr);
    c->Reject(id);
    c->Reject(address,port);
    c->Send(m,nullptr);
    c->Poll();
    c->Dispatch();
    c->SetEvent(&port);
    c->Dump();
    auto s=c->GetStats(-1);
    std::printf(" %08x%08x %08x %04x %zu %llu %llu %d\n",unsigned(id>>32),unsigned(id),
                address,unsigned(port),s.entries.size(),(unsigned long long)s.begin,
                (unsigned long long)s.end,c->Self().expired());
    c->Release();
}

// Supply a live, an empty or a null result from the three offline factories.
struct Probe final : CNetNullConnector {
    std::weak_ptr<INetConnector> self;
    std::weak_ptr<INetConnector> Self() const override { return self; }
};
struct Host final : NetConnectorFactory {
    std::shared_ptr<Probe> instance;
    unsigned which=0,port=0;
    const std::weak_ptr<INetNATTraversalProvider>* provider=nullptr;
    INetConnector* CreateTCP(uint16_t p) override {
        which=1; port=p;
        return instance.get();
    }
    INetConnector* CreateUDP(uint16_t p,const std::weak_ptr<INetNATTraversalProvider>& nat) override {
        which=2; port=p; provider=&nat;
        return instance.get();
    }
    INetConnector* CreateSteam() override {
        which=4;
        return instance.get();
    }
};

void Select(int protocol,uint16_t port,unsigned mode) {
    Host host;
    if (mode) host.instance=std::make_shared<Probe>();
    if (mode==2) host.instance->self=host.instance;
    std::weak_ptr<INetNATTraversalProvider> provider;
    auto weak=NET_CreateConnector(host,ENetProtocol(protocol),port,provider);
    const bool live=!weak.expired();
    if (live && weak.lock().get()!=host.instance.get()) std::abort();
    std::printf("%d %u %u %d %d %ld",protocol,host.which,host.port,host.provider==&provider,
                live,weak.use_count());
    host.instance.reset();
    std::printf(" %d\n",weak.expired());
}

#include "netconnector_script.inc"
}

int main(int argc,char** argv) {
    RunConnectors(argc>1?std::atoi(argv[1]):256);
}
