#include "weapon_script.h"
#include "unit_runtime.h"
#include "engine_stats.h"
#include "../attacker_fixture.h"

namespace attackertest {
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Notice {
    U vt,prev=P(&prev),next=P(&prev),id;
    static void __thiscall OnEvent(Notice* self,U event) { Event(self->id,event); }
    explicit Notice(U n) : id(n) {
        static U method=P(reinterpret_cast<void*>(OnEvent));vt=P(&method);
    }
    void Add(U head) {
        prev=Word(head);next=head;
        Word(prev+4)=Word(head)=P(&prev);
    }
};
struct Original {
    script32::State state;
    unit32::Unit owner;
    unit32::Entity victim;
    U u=owner.Obj(),e=victim.Obj(),sim[0xb70/4]{};
    U bp[count][0x3c0/4]{},attacker[0xb0/4]{},a=P(attacker);
    U slots[count]{},tasks[count]{},threads[count]{};
    Notice first{1},second{2};
    U impact[2]{},beam[2]{};
    void Attach(U p,const char* name) {
        U vt=Word(p);Call(0x4fb060,{},{p});Word(p)=vt;
        scripttask32::Attach(state,p,name);
    }
    Original() {
        Check(!state.Run(setup));
        Call(0x6936c0,{},{a});
        Check(Word(a)==0x1367f84 && Word(a+12)==0x1368034);
        Check(!Call(0x692f70,{0,a}) && !Call(0x693c50,{0,a}) && !Call(0x692fa0,{0,a}));
        Check(!(Call(0x692fe0,{0,a})&255) && !(Call(0x692ff0,{0,a})&255) && !(Call(0x693b80,{0,a})&255));
        Check(Call(0x692f80,{0,a})==a+0x68 && !Word(a+0x68) && Word(a+0x80)==~0u);
        U L=state.Get();
        Call(0x693000,{0,a},{P(state.wrapper)});
        Check(state.Top()==1 && Word(Word(L+0x20)-8)==0);Call(0x426690,{},{L,1});
        Attach(u+8,"owner");Attach(e,"victim");
        scripttask32::Attach(state,a+12,"attacker");
        Call(0x693000,{0,a},{P(state.wrapper)});
        Check(state.Top()==1 && Word(Word(L+0x20)-4)==Word(a+0x34));
        Call(0x426690,{},{L,1});
        Word(u+0x198)=0x810011ee;Word(u+0x1ac)=P(sim);Word(u+0x848)=a;Word(a+0x40)=u;
        Call(0xb7f3f0,{P(sim)+0x58});
        Word(a+0x90)=Call(0xefe00e,{},{4*count});Word(a+0x94)=Word(a+0x98)=Word(a+0x90)+4*count;
        Word(a+0xa0)=Call(0xefe00e,{},{4*count});Word(a+0xa4)=Word(a+0xa8)=Word(a+0xa0)+4*count;
        U stage=Call(0x692f90,{0,a});
        Check(stage==a+0x54);
        for (U i=0;i<count;++i) {
            U w=slots[i]=Call(0xefe00e,{},{0x1a0});
            std::memset(reinterpret_cast<void*>(w),0,0x1a0);
            Word(w)=0x137b048;Word(w+16)=0x137b050;
            Attach(w+16,tables[i]);
            Word(w+0x44)=P(sim);Word(w+0x48)=Word(w+0xa4)=P(bp[i]);
            Word(w+0x50)=a;Word(w+0x54)=u;Word(w+0x94)=i;
            U label=P(bp[i])+0x2e8;
            Word(label+24)=15;
            Call(0x405770,{0,label},{P(labels[i]),U(std::strlen(labels[i]))});
            Word(Word(a+0x90)+4*i)=w;
            U t=tasks[i]=Call(0xefe00e,{},{0x34});
            Check(Call(0x696820,{0,0,0,0,0,w},{t,a})==t);
            Check(Word(t+0x30)==u && Word(t+0x28)==w && Word(t+0x2c)==a);
            Word(Word(a+0xa0)+4*i)=t;
            threads[i]=Call(0x408e30,{0,0,0,0,t,stage},{0});
        }
        first.Add(a+4);second.Add(a+4);
        impact[0]=tasks[0]+0x1c;Word(impact[0])=P(impact);
        beam[0]=tasks[1]+0x24;Word(beam[0])=P(beam);
    }
    void Validate() {
        U scratch[0xb0/4]{};
        Call(0x6937c0,{P(scratch)});
        Check(scratch[0]==0x1367d44 && scratch[1]==P(scratch+1) && scratch[2]==scratch[1]);
        Call(0x692800,{0,P(scratch)},{0});
        Call(0x6937d0,{P(scratch)});
        Check(scratch[0]==P(scratch) && scratch[1]==scratch[0]);
        for (U ctor:{0x696700,0x696740}) {
            U link[2]{P(scratch+1),0};
            Call(ctor,{P(scratch)});
            Check(!scratch[1]);
            scratch[1]=P(link);
            Call(ctor+16,{0,P(scratch)});
            Check(!link[0] && !scratch[1]);
        }
        Call(0x6936c0,{},{P(scratch)});
        Call(0x6a06d0,{0,P(scratch+3)},{0});
        U temp[13]{};
        Call(0x696640,{},{P(temp)});
        Check(!temp[10] && !temp[11] && !temp[12] && !temp[3]);
        Check(taskcounts32::Count(0x69adc0)==4 && Call(0x692f70,{0,a})==u);
        Call(0x6966e0,{0,P(temp)},{0});
        Check(Call(0x692fa0,{0,a})==count && !Call(0x694a80,{0,a},{count}) && !Call(0x694a80,{0,a},{~0u}));
        auto lookup=[&](const char* key,U len) {
            stats32::Text label{};label.capacity=15;
            Call(0x405770,{0,P(&label)},{P(key),len});
            auto result=Call(0x694ab0,{0,a},{P(&label)});
            Call(0x4034a0,{0,P(&label)});
            return result;
        };
        Check(lookup(labels[0],5)==slots[0] && lookup("Laser\0extra",11)==slots[0]);
        Check(lookup(labels[1],U(std::strlen(labels[1])))==slots[1]);
        Check(!lookup("laser",5));
        Call(0x693b30,{0,a});Call(0x694650,{0,a});Events();
    }
    void Events() {
        Check(!state.Top());
        U L=state.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf("[%s]",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Check(!state.Run("result=''"));
    }
    void Trace() {
        Print((Call(0x693b80,{0,a})&255)+2*(Call(0x692fe0,{0,a})&255)+4*(Call(0x692ff0,{0,a})&255));
        Print(Word(a+0x88));Print(Word(a+0x50));
        U body=slots[1];
        U t=Call(0x694290,{0,a},{P(&body)});
        Print((t?4u:0u)+Word(body+0x94));
        if (t) Check(t==body+0x5c);
        for (U i=0;i<count;++i) {
            Print(Word(slots[i]+0x5c));Print(Word(threads[i]+20));Print(U(Byte(threads[i]+24)));
        }
    }
    void Run(const Sample& s) {
        Call(0x693c60,{0,a},{Call(0x694a80,{0,a},{s.primary})});
        U previous=Call(0x693c50,{0,a});
        Call(0x693c60,{0,a},{0});Check(previous==Call(0x693c50,{0,a}));
        Print(previous?Word(previous+0x94)+1:0u);
        Call(0x692fd0,{0,a},{U(s.Bit(2))});Byte(a+0xad)=s.Bit(3);
        Call(0x692fc0,{0,a},{s.flags});
        if (s.Bit(4)) Call(0x692fb0,{0,a});
        Call(0x694320,{0,a},{s.event});Call(0x694320,{0,a},{s.event});
        for (U i=0;i<count;++i) {
            U w=slots[i],b=P(bp[i]);
            Byte(w+0x10c)=s.Bit(5+i);Word(w+0x5c)=(s.mode+i)%3;
            Call(0x664000,{w+0x60,Word(w+0x5c)==1?e:0});
            Byte(b+0x13c)=s.Bit(28+i);Byte(b+0x133)=s.Bit(8+i);Byte(b+0x130)=s.Bit(11+i);
            Byte(b+0x123)=s.Bit(17+i);Word(b+0x118)=Bits(s.seconds);
            Call(0x408250,{tasks[i],53},{0});
            if (s.Bit(20+i)) Call(0x4087f0,{threads[i]});
            Call(0x694350,{0,a},{w,U(s.Bit(24+i))});
        }
        Trace();
        U target[8]{s.type==3?1u:s.type,0,0,Bits(float(s.index)),Bits(1),Bits(2),U(-1),1};
        Call(0x664000,{P(target+1),s.type==1?e:0});
        Call(0x6946b0,{0,a},{P(target)});
        Check(Call(0x692650,{0,0,a+0x68,0,P(target)})&255);
        Trace();
        if (s.Bit(27)) Call(0x692760,{0,a});
        Call(0x664000,{P(target+1),0});
    }
    void Digest() {
        U words[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(words)});
        for (U word:words) Print(word);
        for (U i=0;i<count;++i) {
            Call(0x664000,{slots[i]+0x60,0});
            Call(0x4fb400,{},{slots[i]+16});
            Call(0xbbc8a0,{},{slots[i]});
            Call(0x4034a0,{0,P(bp[i])+0x2e8});
        }
        Word(a+0x94)=Word(a+0x90);
        Call(0x692840,{P(&first.prev)});Call(0x692860,{P(&second.prev)});
        Call(0x6937a0,{0,a},{0});
        Check(!impact[0] && !beam[0]);
        Check(!Word(e+4));
        Call(0x4fb400,{},{e});Call(0x4fb400,{},{u+8});
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x69adc0) && !taskcounts32::Count(0x409980));
    }
};
} // namespace attackertest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=attackertest::Cases<attackertest::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
