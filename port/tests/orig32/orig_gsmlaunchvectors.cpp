#include "bvser.h"
#include "session_storage.h"
#include "vector_length.h"
#include "../gsmlaunchvectors_fixture.h"

namespace launchvectors {
using bvser32::Word;
struct Vec {
    U proxy=0,first=0,last=0,cap=0;
    void Empty() const { Check(!first && !last && !cap); }
};
struct Army {
    Vec ids;
    stats32::Text name;
    unsigned char human,unknown,pad[2];
    U next;
};
static_assert(sizeof(Army)==0x34);

struct Original {
    Vec groups,names,humans;
    U markers[maxEntries]{};
    Original() {
        names.first=names.last=names.cap=humans.first=humans.last=humans.cap=1;
        Call(0xadcef0,{P(&names)});
        Call(0xadcf90,{P(&humans)});
        names.Empty(); humans.Empty();
    }
    ~Original() {
        Call(0xadcb30,{0,0,0,0,P(&groups)});
        Call(0xadcf00,{P(&names)});
        Call(0xadcfa0,{0,0,0,0,P(&humans)});
        groups.Empty(); names.Empty(); humans.Empty();
    }
    static std::string Name(const Army& a) { return std::string(a.name.c_str(),a.name.size); }
    static void Verify(const Army& a,Step s) {
        Check(a.ids.last-a.ids.first==4*s.Count() && Name(a)==s.Name());
        for (U k=0;k<s.Count();++k) Check(Word(a.ids.first+4*k)==s.Player(k));
        Check(a.next==s.Next() && a.human==s.Human());
    }
    static void Drop(Army& a,U fn) {
        Call(fn,{0,0,0,0,P(&a)});
        a.ids.Empty();
        Check(a.name.capacity==15 && !a.name.size && !*a.name.c_str());
    }
    void Group(Step s) {
        Army row{},other{};
        Call(0xadb2c0,{P(&row)});
        row.ids.Empty();
        Check(row.name.capacity==15 && !row.name.size);
        row.ids.first=Call(0xefe00e,{},{4*(s.Count()+4)});
        row.ids.last=row.ids.first+4*s.Count();
        row.ids.cap=row.ids.last+16;
        for (U k=0;k<s.Count();++k) Word(row.ids.first+4*k)=s.Player(k);
        row.human=s.Human(); row.next=s.Next();
        auto name=s.Name();
        Call(0x405770,{0,P(&row.name)},{P(name.data()),U(name.size())});
        Call(s.Seed()&1?0xae2630:0xae3850,{0,0,0,0,0,P(&row)},{P(&other)});
        Verify(other,s);
        Check(other.ids.first!=row.ids.first && other.ids.last==other.ids.cap);
        Drop(row,0xadb2e0);
        Verify(other,s);
        U at=groups.first+s.At()*0x34;
        U source=s.Alias()?groups.first+s.From()*0x34:P(&other);
        if (s.At()==s.n) Call(0xadcbc0,{P(&groups),source});
        else {
            U out=0;
            Check(Call(0xadda00,{0,0,0,0,0,P(&groups)},{P(&out),at,source})==P(&out));
            Check(out==groups.first+s.At()*0x34);
        }
        if (s.Seed()%3) Drop(other,0xae2680);
        else {
            Call(0xade8f0,{0,P(&other)+0x34},{P(&other)});
            other.ids.Empty();
            Check(other.name.capacity==15 && !other.name.size);
        }
        Check(groups.last-groups.first==(s.n+1)*0x34);
        if (!s.Alias()) Verify(reinterpret_cast<const Army*>(groups.first)[s.At()],s);
    }
    void Insert(Step s) {
        Group(s);
        auto text=s.ScenarioName();
        U name=P(text.c_str()),copy=0;
        Call(0xae38e0,{0,P(&copy)},{P(&name)});
        Check(std::string(copy?reinterpret_cast<const char*>(copy):"")==text.c_str());
        U src=s.Alias()?names.first+4*s.From():P(&copy);
        if (s.At()==s.n) Call(0xadcf30,{0,0,src,0,0,P(&names)});
        else Call(0xadf3c0,{},{P(&names),names.first+4*s.At(),src});
        Call(0xadf3a0,{P(&copy),0,0,0,0,P(&copy)+4});
        markers[s.n]=s.Seed();
        U player=s.Empty()?0:P(markers+s.n);
        src=s.Alias()?humans.first+4*s.From():P(&player);
        Call(0xadf780,{0,P(&humans)},{humans.first+4*s.At(),src});
        Check(names.last-names.first==4*(s.n+1) && humans.last-humans.first==4*(s.n+1));
        Sizes((groups.cap-groups.first)/0x34,(names.cap-names.first)/4,(humans.cap-humans.first)/4);
    }
    void Read(U j,Step s) {
        const auto& g=reinterpret_cast<const Army*>(groups.first)[j];
        Verify(g,s);
        U name=Word(names.first+4*j),player=Word(humans.first+4*j);
        Check(std::string(name?reinterpret_cast<const char*>(name):"")==s.ScenarioName().c_str());
        Check(player==(s.Empty()?0:P(markers+s.n)));
        Item((g.ids.last-g.ids.first)/4,(g.ids.cap-g.ids.first)/4,g.next,g.human,player?Word(player):~0u);
    }
    static void Limits() {
        Check(Call(0xade8e0)==0xffffffffu/0x34);
        for (U fn:{0xadec10,0xadf6f0,0xadf990}) {
            HookJump(0xf0dc2a,reinterpret_cast<void*>(fn==0xadec10?
                     vector32::CaptureAlignedThrow:vector32::CaptureThrow));
            vector32::captured=false;
            Call(fn);
            Check(vector32::captured);
            std::puts(vector32::expectedMessage);
        }
    }
};
} // namespace launchvectors

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    storage32::Blocks(0xae1330,0x34,0,{0xade9c0});
    storage32::Blocks(0xae1380,4,0,{0xadf457});
    storage32::Blocks(0xae1580,4,0,{0xadf81a});
    vector32::Cleanup(0xade910,{0xadeab2,0xadeb84});
    vector32::Cleanup(0xadf3c0,{0xadf52c,0xadf633});
    vector32::Cleanup(0xadf780,{0xadf8ce,0xadf8da});
    storage32::Calls(0xadeac8,0xade8f0);
    storage32::Calls(0xadeb94,0xade8f0);
    storage32::Calls(0xadf53d,0xadf3a0);
    storage32::Calls(0xadf642,0xadf3a0);
    storage32::Calls(0xadf8d2,0xbbc8a0);
    storage32::Release(0xae1ca0,0xae1cf8,0xae1d02,0xae2680);
    storage32::Release(0xae1d40,0xae1ddc,0xae1ded,0xefe003);
    storage32::Release(0xae41b0,0xae4207,0xae4211,0xae2680);
    storage32::Release(0xae4240,0xae42dc,0xae42ed,0xefe003);
    return launchvectors::Run<launchvectors::Original>(argc,argv);
}
