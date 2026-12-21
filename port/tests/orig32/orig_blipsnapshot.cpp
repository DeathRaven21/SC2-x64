#include "sti_snapshot.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../blipsnapshot_fixture.h"

namespace blipsnapshot {
using bvser32::Word;
struct Creation {
    U id,bp,flags,entityFlag,unitFlag,stats,owner,detail;
    float values[3];
    U last;
};
static_assert(sizeof(Creation)==48);
struct Original {
    stats32::Vector<Creation> constants{};
    stats32::Vector<snaps::UnitEntry> units{};
    U refs[3][3]{{0,1,1},{0,1,1},{0,1,1}};
    struct Temporary {
        Creation c{};
        snaps::UnitEntry u{};
        Temporary(Original& host,Sample s) {
            c.id=u.id=s.word;
            c.bp=s.Id(1);
            c.flags=s.Id(2);
            c.entityFlag=s.Flag(3);
            c.unitFlag=s.Flag(4);
            c.detail=s.Flag(6);
            c.last=s.Flag(7);
            if (s.Flag(0)) {
                c.stats=1;c.owner=P(host.refs[0]);++host.refs[0][1];
            }
            for (U i=0;i<3;++i) c.values[i]=s.Value(i);
            auto& v=u.value;
            v.Init();
            u.extra=s.Id(3);
            Word(P(&v))=s.Id(4);
            for (U i=0;i<2;++i) if (s.Flag(i+1)) {
                v.poses[i]={i+2,P(host.refs[i+1])};++host.refs[i+1][1];
            }
            for (U i=0;i<s.Count();++i) v.lists[1].Push(s.Id(i));
            auto& text=v.strings[0];
            text.size=std::snprintf(text.small,sizeof text.small,"%x",s.word);
        }
        ~Temporary() {
            Call(0x68c010,{P(&c)});
            u.value.Destroy();
        }
    };
    void Seed(Sample s,U count,U room) {
        Temporary temp(*this,s);
        if (!room) return;
        U a=Call(0x68bcb0,{0,room}),b=Call(0xefe00e,{},{room*0x460});
        constants.begin=reinterpret_cast<Creation*>(a);
        constants.cap=constants.begin+room;
        units.begin=reinterpret_cast<snaps::UnitEntry*>(b);
        units.cap=units.begin+room;
        U p=Call(0x6823a0,{0,0,P(&temp.c),0,count,a});
        U q=Call(0x682440,{0,0,P(&temp.u),0,count,b});
        constants.end=constants.begin+count;
        units.end=units.begin+count;
        Check(p==P(constants.end) && q==P(units.end));
    }
    void Insert(Sample s,U at,U source) {
        Temporary temp(*this,s);
        U n=snaps::Size(constants);
        U first=0,pos=0,result=0;
        Check(Call(0x685350,{P(&first),P(constants.begin)})==P(&first));
        Check(Call(0x685360,{P(&pos),at},{P(&first)})==P(&pos));
        Check(pos==P(constants.begin)+at*48);
        U from=source==n?P(&temp.c):P(constants.begin+source);
        Check(Call(0x682330,{0,0,0,0,0,P(&constants)},{P(&result),pos,from})==P(&result));
        Check(result==P(constants.begin+at) && snaps::Size(constants)==n+1);
        Out(Word(result));
        from=source==n?P(&temp.u):P(units.begin+source);
        Check(Call(0x6823d0,{0,0,0,0,0,P(&units)},{P(&result),P(units.begin)+at*0x460,from})==P(&result));
        Check(result==P(units.begin+at) && snaps::Size(units)==n+1);
        Out(Word(result));
    }
    void Show() {
        Out(snaps::Size(constants));
        for (auto& r:refs) Out(r[1]);
        for (auto* p=constants.begin;p!=constants.end;++p) {
            Out(p->id); Out(p->bp); Out(p->flags); Out(p->entityFlag&255);
            Out(p->unitFlag&255); Out(p->stats); Out(p->detail&255);
            Check(p->owner==(p->stats?P(refs[0]):0));
            for (float x:p->values) Out(Bits(x));
            Out(p->last&255);
        }
        Out(snaps::Size(units));
        for (auto* p=units.begin;p!=units.end;++p) {
            auto& v=p->value;
            Out(p->id); Out(p->extra); Out(Word(P(&v)));
            for (U i=0;i<2;++i) {
                Out(v.poses[i].object);
                Check(v.poses[i].control==(v.poses[i].object?P(refs[i+1]):0));
            }
            auto& list=v.lists[1];
            Out(list.Size());
            for (U i=0;i<list.Size();++i) Out(list.begin[i]);
            std::printf(" %s",v.strings[0].c_str());
        }
    }
    void End() {
        Call(0x68bc90,{0,P(constants.end)},{P(constants.begin)});
        Call(0xbbc8a0,{},{P(constants.begin)});
        Call(0x620ff0,{P(units.begin),0,0,0,0,P(units.end)});
        Call(0x621060,{P(units.begin)});
        for (auto& r:refs) { Out(r[1]);Check(r[1]==1); }
    }
};
} // namespace blipsnapshot

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x106f570);
    vector32::Cleanup(0x683980,{0x683b3a,0x683c02});
    vector32::Cleanup(0x683c80,{0x683e49,0x683f42});
    vector32::Cleanup(0x6890e0,{0x689153});
    vector32::Cleanup(0x68b3c0,{0x68b433});
    int rc=blipsnapshot::Run<blipsnapshot::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x68bd20);
    blipsnapshot::Check(vector32::captured);
    return rc;
}
