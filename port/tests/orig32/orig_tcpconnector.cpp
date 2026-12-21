#include "net_tcp.h"
namespace tcpfixture {
using tcp32::NetSocket;
using tcp32::InvalidSocket;
struct TCPHost : tcp32::TCPHost {
    virtual int SelectConnect(NetSocket,bool&,bool&)=0;
};
}
#include "../tcpconnector_fixture.h"

namespace tcpfixture {
static Word& At(Word a) { return *reinterpret_cast<Word*>(a); }
static Word Slot(Word object,unsigned i) { return At(At(object)+4*i); }

static int __stdcall Select(int nfds,Word* read,Word* write,Word* except,const int* timeout) {
    if (nfds || read || !write || !except || *write!=1 || *except!=1 || write[1]!=except[1]
        || !timeout || timeout[0] || timeout[1]) std::abort();
    bool w=false,e=false;
    int result=static_cast<Host*>(net32::current)->SelectConnect(write[1],w,e);
    *write=Word(w);
    *except=Word(e);
    return result;
}
static int __stdcall IsSet(NetSocket s,Word* set) {
    if (!set || *set>1 || set[1]!=s) std::abort();
    return int(*set);
}

struct Conn {
    Word instance=0;
    explicit operator bool() const { return instance!=0; }
    void Info() const {
        Word text[7]{};
        if (Call(Slot(instance,6),{0,instance},{P(text)})!=P(text)) std::abort();
        const char* name=reinterpret_cast<const char*>(text[6]<16 ? P(text+1) : text[1]);
        uint64_t id=~uint64_t(0);
        if (Call(Slot(instance,8),{0,instance},{P(&id)})!=P(&id)) std::abort();
        Report(Id(Call(0x4b10d0,{instance})),Call(0x4b10e0,{instance}),
               Call(Slot(instance,0),{0,instance}),uint16_t(Call(Slot(instance,1),{0,instance})),
               name,float(CallF(Slot(instance,2),{0,instance})),
               float(CallF(Slot(instance,3),{0,instance})),id);
        Call(0x4034a0,{0,P(text)});
    }
    void Send(const std::string& raw) {
        Word msg[20]{};
        Call(0x4a93a0,{},{P(msg),uint8_t(raw[0]),Word(raw.size()-3)});
        std::memcpy(reinterpret_cast<char*>(msg[0])+3,raw.data()+3,raw.size()-3);
        Call(Slot(instance,4),{0,instance},{P(msg)});
        Call(0x4a7290,{0,0,0,0,P(msg)});
    }
    void CloseSend() { Call(Slot(instance,5),{0,instance}); }
    void Disconnect() { Call(Slot(instance,7),{0,instance}); }
};

struct Session : Observer {
    struct Receiver {
        Word* slots;
        Word prev,next;
        Session* owner;
    } sink;
    Word instance=0;
    Session(Host& h,uint16_t port,bool wake=false) {
        tcp32::RedirectTCP(h);
        SetImport(0x10c595c,reinterpret_cast<void*>(Select));
        SetImport(0x10c59ec,reinterpret_cast<void*>(IsSet));
        static Word vt[]={P(reinterpret_cast<void*>(Receive))};
        sink={vt,P(&sink.prev),P(&sink.prev),this};
        if (wake) {
            h.local=port;
            instance=P(std::calloc(1,0x28));
            Call(0x4b25e0,{instance,Handle(h.next++)});
            At(instance+0x1c)=0x173;
        } else instance=Call(0x4b24d0,{0,0,0,0,0,port});
    }
    ~Session() {
        Drop();
        Call(0x4a44c0,{},{P(&sink)});
    }
    void Drop() {
        auto p=instance;
        instance=0;
        if (p) Call(Slot(p,1),{0,p});
    }
    void Basics() {
        auto invoke=[&](Word slot,std::initializer_list<Word> args={}) {
            return Call(Slot(instance,slot),{0,instance},args);
        };
        Word weak[]={1,1},stats[8]{},id[]={1234,0},msg[20]{};
        std::memset(stats,0xff,sizeof stats);
        if (invoke(2)!=1 || invoke(18,{P(weak)})!=P(weak) || weak[0] || weak[1]) std::abort();
        if (invoke(17,{P(stats),100})!=P(stats) || stats[0]!=~Word(0)) std::abort();
        for (int i=1;i<8;++i) if (stats[i]) std::abort();
        if (invoke(4,{1234,0}) || (invoke(6,{P(id)})&255) || id[0]!=1234 || id[1]
            || invoke(8,{1234,0})) std::abort();
        invoke(10,{1234,0});
        Call(0x4a93a0,{},{P(msg),66,0});
        invoke(12,{P(msg),0});
        Call(0x4a7290,{0,0,0,0,P(msg)});
        invoke(16);
        std::printf("port%u ",invoke(3)&65535);
    }
    Conn Connect(Word a,uint16_t p) { return {Call(Slot(instance,5),{0,instance},{a,p})}; }
    Conn Accept(Word a,uint16_t p) { return {Call(Slot(instance,9),{0,instance},{a,p})}; }
    void Reject(Word a,uint16_t p) { Call(Slot(instance,11),{0,instance},{a,p}); }
    bool Pending(Word& a,uint16_t& p) { return Call(Slot(instance,7),{0,instance},{P(&a),P(&p)})&255; }
    void Poll() { Call(Slot(instance,13),{0,instance}); }
    void Dispatch() { Call(Slot(instance,14),{0,instance}); }
    void SetEvent(unsigned ev) { Call(Slot(instance,15),{0,instance},{ev}); }
    void Arm(Conn c) { Call(0x4a4330,{c.instance+4},{1,200,P(&sink)}); }
    static void __thiscall Receive(Receiver* r,Word* msg,Word dispatcher) {
        auto& owner=*r->owner;
        switch (owner.Note(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0])) {
        case 1: Conn{dispatcher-4}.Disconnect(); break;
        case 2: owner.Drop(); break;
        }
    }
    void DropPartial(Host& h) {
        Word partial=At(instance+0x18);
        if (partial==instance+0x14 || At(partial+12)!=Handle(2)) std::abort();
        h.channel[2].quietClose=true;
        Drop();
        // The retail destructor unlinks a still-live partial ring. Assert
        // the difference, then release the orphan explicitly in this runner.
        if (h.channel[2].closed || At(partial)!=partial || At(partial+4)!=partial) std::abort();
        Call(0x4b2260,{0,0,0,0,partial});
        std::free(reinterpret_cast<void*>(partial));
    }
};

static void CheckLinks() {
    for (auto addr:{0x4b2630u,0x4b2650u,0x4b31e0u,0x4b3210u}) {
        Word a[2],b[2];
        a[0]=a[1]=P(b); b[0]=b[1]=P(a);
        Call(addr,{P(a)});
        if (a[0]!=P(a) || a[1]!=P(a) || b[0]!=P(b) || b[1]!=P(b)) std::abort();
    }
    Word owner[2],one[2]={P(owner+1),0},two[2]={P(owner+1),P(one)};
    owner[1]=P(two);
    if (Call(0x4b3370,{P(one)})!=P(owner)) std::abort();
    Call(0x4b3350,{0,P(one)});
    if (owner[1]!=P(two) || two[1]) std::abort();
    Call(0x4b3350,{0,P(two)});
    if (owner[1]) std::abort();
}
} // namespace tcpfixture

#include "../tcpconnector_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    *reinterpret_cast<int64_t*>(0x18ca790)=1048576;
    *reinterpret_cast<float*>(0x18ca78c)=1.f/1048576;
    tcpfixture::CheckLinks();
    tcpfixture::Run(argc>1 ? std::atoi(argv[1]) : 256);
}
