#include "vector_length.h"
#include "../scenerequest_fixture.h"

namespace scenerequest {
static U Word(U p) { return *reinterpret_cast<U*>(p); }
struct Request { U kind;const char* name;bool flag;const char* arg; };
static_assert(sizeof(Request)==16);
struct Original {
    struct Host { U* vt;char* name;U id;Original* owner; };
    Host* hosts[slots]{};
    U count=0;
    static void __thiscall Notify(Host* h,const Request* r) {
        Event(h->id,r->kind,r->name,r->flag,r->arg);
        if (r->kind==3) h->owner->Add("late");
    }
    void Add(const char* name) {
        static U methods[]{0x00b226c0,P(reinterpret_cast<void*>(Notify))};
        Check(count<slots);
        U address=Call(0xefe00e,{},{sizeof(Host)});
        Check(Call(0xb22660,{},{address,P(name)})==address);
        auto* host=reinterpret_cast<Host*>(address);
        Check(P(host->vt)==0x13a546c && host->vt[0]==0xb226c0);
        host->vt=methods;
        host->owner=this;
        host->id=count;
        hosts[count++]=host;
    }
    void Remove(U n) {
        auto* h=hosts[n];
        auto p=P(h);
        Check(Call(h->vt[0],{0,p},{n&1})==p);
        if (!(n&1)) Call(0xbbc8a0,{},{p});
        hosts[n]=nullptr;
    }
    void Clear() {
        for (U n=0;n<count;++n) if (hosts[n]) Remove(n);
        count=0;
        Check(Word(0x18f2444)==Word(0x18f2448));
    }
    void Fifo() {
        Remove(2);
        // The first slot was retired even though the third object died.
        // Look up only the surviving first record before draining the list.
        U first=Word(0x18f2444);
        Check(Word(first)==P(hosts[1]) && Word(0x18f2448)==first+8);
        Check(Call(0xb26d50,{},{P("middle")})==P(hosts[1]));
    }
    void Vector(const Trial& t) {
        stats32::Vector<Host*> v{};
        if (auto n=t.Reserve()) {
            v.begin=v.end=reinterpret_cast<Host**>(Call(0xb2fbb0,{0,n}));
            v.cap=v.begin+n;
        }
        for (U j=0;j<17;++j) {
            auto* value=hosts[(t.i+j)%count];
            auto source=t.Source(j);
            Call(0xb2c460,{P(source<j ? v.begin+source:&value)},{P(&v),P(v.begin)+4*t.Position(j)});
            Check(U(v.end-v.begin)==j+1);
            std::printf("%u,",U(v.cap-v.begin));
        }
        for (auto** p=v.begin;p!=v.end;++p) std::printf("%u",(*p)->id);
        Call(0xbbc8a0,{},{P(v.begin)});
    }
    void Frame(const Trial& t) {
        std::putchar('|');
        // Inline user frame loop at 0xa8acd0. Lookup is repeated for each
        // command, even if a previous callback changed the registry.
        t.Requests([](U kind,const char* name,bool flag,const char* arg) {
            Request r{kind,name && *name ? name:nullptr,flag,arg};
            U h=Call(0xb26d50,{},{P(r.name)});
            if (h) Call(Word(Word(h)+4),{0,h},{P(&r)});
        });
    }
    void Finish() {
        if (auto p=Word(0x18f2444)) Call(0xbbc8a0,{},{p});
        std::memset(reinterpret_cast<void*>(0x18f2440),0,16);
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0xb2c620);
        Check(vector32::captured);
    }
};
} // namespace scenerequest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return scenerequest::Run<scenerequest::Original>(argc,argv);
}
