#include "strategy_event_links.h"
#include "command_list.h"
#include "pointer_slot.h"
#include "../eventlinks_fixture.h"

namespace eventlinks {
using namespace strategy32;
using namespace strategy32::events;

struct Original {
    struct Event { U vt=0x138ab10,rest[45]{}; } events[3];
    struct Response { U vt=0x138ab04,rest[9]{}; } responses[3];
    Index links;
    static void Register() {
        Redirect();
        Call(0xb5d550);
        strategy32::events::Register();
        bptest::Describe(0x1565820,0xb8);
        bptest::Describe(0x1565844,0x28);
        Original d;
        bptest::Describe(0x1565898,4);
        bptest::TestPointerSlot(eventPtr,event,d.events,0x93ab20,0x93ab30,0x93c950);
        bptest::Describe(0x1565924,4);
        bptest::TestPointerSlot(responsePtr,response,d.responses,0x93ab50,0x93ab60,0x93c980);
        bptest::Describe(0x15658c0,16);
        bptest::Describe(0x1565a48,16);
        bptest::Describe(0x1565950,12);
        Require(Call(0x93de10)==eventMap);
        for (U t:{event,response,eventPtr,responsePtr,eventList,responseList,eventMap})
            bptest::ReleaseType(t);
    }
    static void Finish() { strategy32::events::Finish(); }
    template<class A> void Bind(A& a,bool read) {
        for (auto& x:events) cmdlist32::Bind(a,read,P(&x),event);
        for (auto& x:responses) cmdlist32::Bind(a,read,P(&x),response);
    }
    void ListData(Vector<U>& v,Sample d,U n,bool fill) {
        const bool r=n==15;
        U vec=r?responseList:eventList,ptr=r?responsePtr:eventPtr;
        if (fill) {
            if (d.i%3==1) v.Resize(vec,14);
            v.Resize(vec,d.Length(n));
        }
        v.CheckSize(vec,d.Length(n));
        for (U k=0;k<d.Length(n);++k) {
            U j=d.Pick(n,k);
            U p=j?(r?P(responses+j-1):P(events+j-1)):0;
            U& slot=v.At(vec,ptr,k);
            if (fill) slot=p;
            Require(slot==p);
        }
    }
    void Seed(Sample d) {
        auto* file=std::tmpfile();
        Require(file);
        {
            Writer a(file);
            Bind(a,false);
            Call(Slot(P(&a),8),{0,P(&a)},{d.Count()});
            for (U n=0;n<d.Count();++n) {
                List<U> v;
                ListData(v,d,n,true);
                Call(Slot(P(&a),9),{0,P(&a)},{U(d.Key(n))});
                a.Write(eventList,v.words);
            }
        }
        std::rewind(file);
        {
            Reader a(file);
            Bind(a,true);
            Call(0x937f50,{},{P(&a),links.Addr(),1,0});
        }
        std::fclose(file);
    }
    void Check(Sample d,List<U>& e,List<U>& r) {
        ListData(e,d,13,false);
        ListData(r,d,15,false);
        Require(links.count==d.Index().size());
        U node=Word(links.head);
        for (auto& entry:d.Index()) {
            Require(node!=links.head && Word(node+12)==U(entry.first));
            ListData(*reinterpret_cast<Vector<U>*>(node+16),d,entry.second,false);
            Call(0x93a8a0,{0,0,P(&node)});
        }
        Require(node==links.head);
        bptest::Lexical(eventMap,links.Addr());
        bptest::Lexical(eventList,e.Addr());
        bptest::Lexical(responseList,r.Addr());
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        Seed(d);
        List<U> e,r;
        ListData(e,d,13,true);
        ListData(r,d,15,true);
        Check(d,e,r);
        Writer a(f);
        Bind(a,false);
        U owner[2]{};
        if (i&1) {
            Regs w{};
            w.edi=P(&a);
            Call(0x93db70,w,{links.Addr(),P(owner)});
            Call(0x93b280,w,{e.Addr(),P(owner)});
        } else {
            Call(0x93ddd0,{},{P(&a),links.Addr(),P(owner)});
            Call(0x93bac0,{},{P(&a),e.Addr(),P(owner)});
        }
        a.Write(responseList,r.words);
    }
    void Read(FILE* f,U i) {
        Seed({i+5});
        List<U> e,r;
        ListData(e,{i+3},13,true);
        ListData(r,{i+3},15,true);
        Reader a(f);
        Bind(a,true);
        U owner[2]{};
        if (i&1) {
            Call(0x93da50,{P(&a)},{links.Addr(),P(owner)});
            Call(0x93b240,{P(&a)},{e.Addr(),P(owner)});
        } else {
            Call(0x93dda0,{0,0,0,0,P(&a)},{links.Addr(),P(owner)});
            Call(0x93ba90,{0,0,0,0,P(&a)},{e.Addr(),P(owner)});
        }
        a.Read(responseList,r.words);
        Check({i},e,r);
    }
};
} // namespace eventlinks
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simarmy::Cases<eventlinks::Original>(argc>1 ? std::atoi(argv[1]):512,"eventlinks32.tmp");
}
