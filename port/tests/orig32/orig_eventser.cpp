#include "strategy_events.h"
#include <array>
#include "../eventser_fixture.h"

namespace eventser {
using namespace strategy32;
using namespace strategy32::triggers;
using rootplan32::Stage;

struct Original {
    U brain=brain32archive::Create(),base[49]{};
    U bp[0x94/4]{0x13551bc};
    Original() {
        U ref[2]{};
        Call(Word(Lookup(0x1551c98)+0x54),{},{P(ref),P(base)});
        for (U i=0x38;i<=0x44;i+=4) Word(P(base)+i)=0;
    }
    ~Original() {
        Call(Word(Lookup(0x1551c98)+0x5c),{},{P(base)});
        Call(0x637f00,{},{brain});
    }
    static void Register() {
        condition32::RegisterTasks();
        triggers::Register();
        bptest::Describe(0x156586c,0x5c);
        bptest::ReleaseType(manager);
        U t[26]{};
        Call(0xb5cb00,{0,P(t)});
        t[0]=Word(manager);
        Call(0x936550,{0,0,0,0,P(t)});
        Require(t[3]==1);
        Call(0x936510,{0,0,0,0,P(t)});
        U temp[10]{};
        Call(0x934d30,{P(temp)});
        bptest::CheckObject(P(temp),response);
        Call(0x934d50,{P(temp),P(t)},{P(temp)});
        Require(temp[1]==P(t) && temp[9]==P(temp));
        Call(0x934d80,{0,0,0,0,P(temp)});
        for (U j=0;j<2;++j) {
            U e=Create(j?0x93aec0:0x934bf0,event);
            U r=Create(j?0x93af60:0x935480,response);
            U p=Create(j?0x93b040:0x9365f0,manager);
            U ref[2]{};
            bptest::CheckObject(e,event);
            bptest::CheckObject(r,response);
            Require(Call(Slot(p,2),{0,p})==manager);
            Call(Slot(p,3),{0,p},{P(ref)});
            Require(ref[0]==p && ref[1]==manager);
            for (auto [target,type,fn]:{std::array<U,3>{e,event,0x93aed0},{r,response,0x93af70},
                                         {p,manager,0x93b050}}) {
                Call(fn,{target,0,0,0,P(ref)});
                Require(ref[0]==target && ref[1]==type);
            }
            Call(0x93aea0,{},{e});
            Call(0x93af20,{},{r});
            Destroy(p);
        }
    }
    static void Finish() {
        for (U f:{0x409980,0x409ab0,0x632a40}) Require(!Word(Call(f)+0x24));
        triggers::Finish();
        condition32::FinishTasks();
    }
    void Fill(U p,Stage& stage,Plan d) {
        U thread=Call(0x408e30,{0,0,0,0,p,P(&stage)},{0});
        Word(thread+20)=d.Delay();
        Word(p+0x18)=d.HasBrain()?brain:0;
        Word(p+0x1c)=d.A(); Word(p+0x20)=d.B();
        Word(p+0x54)=d.Period(); Word(p+0x58)=d.Elapsed(); Word(p+0x50)=d.Cursor();
        for (U j=0;j<d.Count();++j) {
            skirmish32::Event definitions[6]{};
            for (U k=0;k<d.Size(j);++k) {
                auto& v=definitions[k];
                skirmish32::Init(2,P(&v));
                v.event=int(d.Index(j,k));
                v.repeat=int(d.Repeat(j,k));
            }
            bp[0x74/4]=P(definitions);
            bp[0x78/4]=bp[0x7c/4]=P(definitions+d.Size(j));
            Call(0x935a00,{},{p,P(bp)});
            U r=At(p+0x30,j);
            Byte(r+8)=d.Exhausted(j);
            Word(r+0x10)=U(d.Hits(j));
            Word(r+0xc)=d.Tag(j);
            if (!d.Blueprint(j)) Word(r+0x24)=0;
            for (U k=0;k<d.Size(j);++k) {
                U e=At(r+0x14,k);
                Word(e+0x38)=U(d.Hits(j,k));
                Byte(e+8)=d.Triggered(j,k);
                Word(e+0xc)=d.Tag(j,k);
                Word(e+0x3c)=d.Base(j,k)?P(base):0;
                reinterpret_cast<category32::Category*>(e+0x10)->Add(d.Ordinal(j,k));
                auto& v=*reinterpret_cast<skirmish32::Event*>(e+0x40);
                squad32::Text(P(&v.category),d.Text(j,k));
                squad32::Text(P(&v.resource),d.Text(j,k+1));
                skirmish32::Drop(2,P(definitions+k));
            }
            bp[0x74/4]=bp[0x78/4]=bp[0x7c/4]=0;
        }
    }
    void Verify(U p,Stage& stage,Plan d) {
        U thread=Word(p+12);
        Require(thread && Word(thread+16)==p && !Byte(p+20) && Word(thread+12)==P(&stage));
        Require(Word(thread+20)==d.Delay() && Word(p+0x18)==(d.HasBrain()?brain:0));
        Require(Word(p+0x1c)==d.A() && Word(p+0x20)==d.B() && Word(p+0x54)==d.Period() &&
                Word(p+0x58)==d.Elapsed() && Word(p+0x50)==d.Cursor());
        U shift=U(d.Existing());
        Require(Size(p+0x30)==d.Count()+shift);
        if (shift) Require(Word(At(p+0x30,0)+16)==913 && !At(p+0x40,0));
        std::map<int,std::vector<U>> entries;
        std::vector<U> queue(shift);
        for (U j=0;j<d.Count();++j) {
            U r=At(p+0x30,j+shift);
            Require(Size(r+0x14)==d.Size(j) && Word(r+4)==Word(p+0x18) && Byte(r+8)==d.Exhausted(j));
            Require(Word(r+0xc)==d.Tag(j) && Word(r+0x10)==U(d.Hits(j)) &&
                    Word(r+0x24)==(d.Blueprint(j)?P(bp):0));
            for (U k=0;k<d.Size(j);++k) {
                U e=At(r+0x14,k);
                Require(Size(e+0xa8)==1 && At(e+0xa8,0)==r);
                Require(Word(e+0x38)==U(d.Hits(j,k)) && Byte(e+8)==d.Triggered(j,k) && Word(e+0xc)==d.Tag(j,k));
                Require(Word(e+0x3c)==(d.Base(j,k)?P(base):0));
                auto& c=*reinterpret_cast<category32::Category*>(e+0x10);
                Require(c.first==d.Ordinal(j,k)/32 && *c.begin==(U(1)<<(d.Ordinal(j,k)%32)));
                auto& v=*reinterpret_cast<skirmish32::Event*>(e+0x40);
                Require(U(v.event)==d.Index(j,k) && U(v.repeat)==d.Repeat(j,k));
                Require(v.category.c_str()==d.Text(j,k) && v.resource.c_str()==d.Text(j,k+1));
                entries[v.event].push_back(e);
                if (v.repeat) queue.push_back(e);
            }
        }
        Require(Word(p+0x2c)==entries.size() && Size(p+0x40)==queue.size());
        U node=Word(Word(p+0x28));
        for (auto& group:entries) {
            Require(Word(node+12)==U(group.first) && Size(node+16)==group.second.size());
            for (U k=0;k<group.second.size();++k) Require(At(node+16,k)==group.second[k]);
            Call(0x93a8a0,{0,0,P(&node)});
        }
        for (U k=0;k<queue.size();++k) Require(At(p+0x40,k)==queue[k]);
        if (!shift) {
            Call(0x9359a0,{0,0,0,0,p});
            std::printf(" %u",Size(p+0x40));
        }
    }
    static void CheckAliases(U a,U p,Plan d,bool read) {
        U action=d.Count()?At(p+0x30,U(read && d.Existing())):0;
        U trigger=action && Size(action+0x14)?At(action+0x14,0):0;
        U owner[2]{},e=read?0:trigger,r=read?0:action;
        if (read) {
            Regs reg{};
            reg.eax=P(owner); reg.ecx=a; reg.esi=a; reg.edi=P(&e);
            Call(d.i%3==0?0x93b1f0:d.i%3==1?0x93ba60:0x93c9f0,reg);
            reg.edi=P(&r);
            Call(d.i%3==0?0x93b2c0:d.i%3==1?0x93bb00:0x93ca80,reg);
        } else if (d.i%3==0) {
            Call(0x93b210,{P(&e),P(owner)},{a});
            Call(0x93b2e0,{P(&r),P(owner)},{a});
        } else if (d.i%3==1) {
            Call(0x93ba70,{P(&e),P(owner),0,0,0,a});
            Call(0x93bb10,{P(&r),P(owner),0,0,0,a});
        } else {
            Call(0x93ca50,{P(owner),e},{a});
            Call(0x93cae0,{P(owner),r},{a});
        }
        U expected=action?Word(action+0x24):0,alias=0;
        if (read && d.i%2) Require(Call(0x93da10,{P(owner),a,0,0,0,P(&alias)})==a);
        else if (read) Call(0x93df10,{P(owner),0,0,0,a,P(&alias)});
        else Call(0x93df70,{P(owner),expected},{a});
        Require(action==r && trigger==e && (!read || expected==alias));
        if (!e) return;
        if (read) {
            e=Create(0x934c00,event);
            r=Create(0x935490,response);
            auto& back=*reinterpret_cast<Vector<U>*>(e+0xa8);
            back.Resize(responseList,1);
            back.At(responseList,responsePtr,0)=0;
        }
        if (d.Mode()%4==0) {
            Call(read?0x93af00:0x93af10,{e},{a});
            Call(read?0x93afa0:0x93afb0,{r},{a});
        } else if (d.Mode()%4==1) {
            Call(read?0x93bfd0:0x93bfe0,{e},{a});
            Call(read?0x93c1a0:0x93c1b0,{r},{a});
        } else if (d.Mode()%4==2) {
            Call(read?0x934c80:0x934c90,{},{a,e,1,0});
            Call(read?0x935510:0x935520,{},{a,r,1,0});
        } else {
            Call(read?0x93cb70:0x93cd10,{a},{e});
            Call(read?0x93ce50:0x93cef0,{a},{r});
        }
        if (read) {
            Require(Size(e+0xa8)==2 && !At(e+0xa8,0) && At(e+0xa8,1)==action);
            Require(Size(r+0x14)==Size(action+0x14) && Word(r+0x24)==Word(action+0x24));
            for (U j=0;j<Size(r+0x14);++j) Require(At(r+0x14,j)==At(action+0x14,j));
            Call(0x93aea0,{},{e});
            Call(0x93af20,{},{r});
        }
    }
    static void SeparateOwners(U a,Plan d,bool read) {
        U owner[2]{},e=0,r=0;
        if (read) {
            Require(Call(0x93da90,{P(owner),0,0,0,0,a},{P(&e)})==a);
            Require(Call(0x93db00,{P(owner),0,0,0,0,a},{P(&r)})==a);
        } else {
            if (d.i&1) {
                e=Create(0x934c00,event);
                Byte(e+8)=0;
                Word(e+0xc)=Word(e+0x3c)=0;
                Word(e+0x38)=d.A();
            }
            if (d.i&2) {
                r=Create(0x935490,response);
                Word(r+4)=Word(r+8)=Word(r+0xc)=Word(r+0x24)=0;
                Word(r+0x10)=U(d.Hits(1));
            }
            if (e && r) {
                auto& actions=*reinterpret_cast<Vector<U>*>(e+0xa8);
                auto& events=*reinterpret_cast<Vector<U>*>(r+0x14);
                actions.Resize(responseList,1);
                actions.At(responseList,responsePtr,0)=r;
                events.Resize(eventList,1);
                events.At(eventList,eventPtr,0)=e;
            }
            Require(Call(0x93dbb0,{P(owner),e},{a})==a);
            Require(Call(0x93dbe0,{P(owner),r},{a})==a);
        }
        Require(bool(e)==bool(d.i&1) && bool(r)==bool(d.i&2));
        if (e && r) Require(At(e+0xa8,0)==r && At(r+0x14,0)==e);
        if (e) { Require(Word(e+0x38)==d.A()); Call(0x93aea0,{},{e}); }
        if (r) { Require(Word(r+0x10)==U(d.Hits(1))); Call(0x93af20,{},{r}); }
    }
    template<class A> void Transfer(A& a,Stage& stage,U& p,Plan d,bool read) {
        cmdlist32::Bind(a,read,P(&stage),rootplan32::stageType);
        cmdlist32::Bind(a,read,brain,brain32archive::type);
        cmdlist32::Bind(a,read,P(base),Lookup(0x1551c98));
        cmdlist32::Bind(a,read,P(bp),spec);
        if (!d.Owned()) cmdlist32::Bind(a,read,p,manager);
        auto field=[&](U type,U slot) {
            if (read) Call(0xb66560,{type,0,0,0,P(&a)},{slot,0});
            else Call(0xb66df0,{P(&a),0,0,0,type},{slot,0});
        };
        if (d.StageFirst()) field(rootplan32::stageType,P(&stage));
        if (d.Owned()) {
            U owner[2]{};
            if (read) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                Require(Word(info) && Word(info+4)==manager);
                p=Word(info);
                Word(info+16)=2;
            } else {
                U ref[]{p,manager};
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            }
        } else if (d.Mode()==2) field(manager,p);
        else if (d.Mode()==3) Call(read?0x936680:0x936690,{},{P(&a),p,1,0});
        else if (d.Mode()==4) Call(read?0x93b080:0x93b090,{read?P(&a):p,read?p:P(&a)});
        else if (read) Call(0x93cfc0,{},{p,P(&a)});
        else Call(0x93d4b0,{0,P(&a)},{p});
        if (!d.StageFirst()) field(rootplan32::stageType,P(&stage));
        CheckAliases(P(&a),p,d,read);
        SeparateOwners(P(&a),d,read);
    }
    void Write(FILE* f,U i) {
        Plan d{i};
        U p=Create(0x936600,manager);
        Stage stage;
        Fill(p,stage,d);
        {
            Writer a(f);
            Transfer(a,stage,p,d,false);
        }
        stage.Destroy();
        Destroy(p);
    }
    void Read(FILE* f,U i) {
        Plan d{i};
        U p=d.Owned()?0:Create(0x936600,manager);
        Stage stage;
        if (d.Existing()) {
            auto& actions=*reinterpret_cast<Vector<U>*>(p+0x30);
            auto& queue=*reinterpret_cast<Vector<U>*>(p+0x40);
            actions.Resize(responseList,1);
            queue.Resize(eventList,1);
            U r=actions.At(responseList,responsePtr,0)=Create(0x935490,response);
            Word(r+16)=913;
            queue.At(eventList,eventPtr,0)=0;
        }
        {
            Reader a(f);
            Transfer(a,stage,p,d,true);
        }
        Verify(p,stage,d);
        U thread=Word(p+12);
        Destroy(p);
        Require(!Word(thread+16));
    }
};
} // namespace eventser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<eventser::Original>(argc>1 ? std::atoi(argv[1]):512,"eventser32.tmp");
}
