#include "user_selection.h"
#include "taskcounts.h"
#include "vector_unwind.h"
#include "../sessionevents_fixture.h"

namespace sessionevents {
using bvser32::Word;
static U callbacks[3]{},registered;
static int __cdecl RegisterCleanup(U p) {
    EnsureEvent(registered<3);
    callbacks[registered++]=p;
    return 0;
}
static void Handler(U info,U fn,U resume) {
    U block=Word(info+16),entry=Word(block+16);
    EnsureEvent(Word(info)==0x19930522 && Word(info+12)==1 && Word(block+12)==1);
    EnsureEvent(Word(entry)==9 && Word(entry+4)==0x151cc68 && Word(entry+12)==fn);
    EnsureEvent(Call(fn)==resume);
}

// Exercise the alternate constructors and ring helpers separately from
// the startup list. The static registration flag remains set throughout.
static void Helpers() {
    U list=0x18f9694;
    EnsureEvent(Call(0xa68500)==list);
    EnsureEvent(Call(0xa68120)==0x152acbc);
    EnsureEvent(Call(0xa68390)==0x152accc);
    EnsureEvent(Word(list+8)==Word(list+4)+8);
    U item[4]{};
    EnsureEvent(Call(0xa67780,{0,0,0,0,P(item)})==P(item));
    EnsureEvent(Word(Word(list+4)+8)==P(item) && item[0]==0x139bc80);
    Call(0xa68160);
    Call(0xa683d0);
    Call(0xa68520);
    EnsureEvent(Call(0xa68710)==list);
    EnsureEvent(Call(0xa688f0,{0,0,0,0,14})&255);
    EnsureEvent(Word(list+4)==Word(list+8) && Word(list+12)==Word(list+4)+56);
    Call(0xa68930);
    Call(0xa68730);
    EnsureEvent(!Word(list+4) && !Word(list+8) && !Word(list+12));

    for (U set:{0u,1u}) {
        U init=set?0xa68410:0xa681a0,finish=set?0xa686f0:0xa686d0;
        U link=set?0xa68650:0xa685d0,again=set?0xa68830:0xa687e0;
        U self[3]{},channel[2]{};
        U prev=P(channel),node=P(self+1);
        Call(init,{P(self)});
        Call(set?0xa686a0:0xa68620,{prev});
        EnsureEvent(channel[0]==prev && channel[1]==prev && self[1]==node && self[2]==node);
        for (auto fn:{link,again}) {
            Call(fn,{P(self),prev});
            EnsureEvent(channel[0]==node && channel[1]==node && self[1]==prev && self[2]==prev);
            Call(fn+0x30,{fn==link?P(self):node});
            EnsureEvent(channel[0]==prev && channel[1]==prev && self[1]==node && self[2]==node);
        }
        Call(set?0xa68a00:0xa689d0,{node,prev});
        EnsureEvent(channel[0]==node && channel[1]==node);
        Call(set?0xa686b0:0xa68630,{node});
        EnsureEvent(channel[0]==prev && channel[1]==prev && self[1]==node && self[2]==node);
        Call(link,{P(self),prev});
        Call(finish,{P(self)});
        EnsureEvent(channel[0]==prev && channel[1]==prev && self[1]==node && self[2]==node);
    }
}

struct Original {
    script32::State vm;
    orders32::Unit units[4],other;
    U session[0x40/4]{};
    static void __thiscall Attach(U self,U input) {
        EnsureEvent(input==Word(0x18ca63c));
        Notice(Word(self+4),true);
    }
    static void __thiscall Detach(U self,U input) {
        EnsureEvent(input==Word(0x18ca63c));
        Notice(Word(self+4),false);
    }

    Original() {
        session[0]=session[1]=P(session);
        session[2]=session[3]=P(session+2);
        session[0x28/4]=P(vm.wrapper);
        Word(0x18ca63c)=P(session);
        EnsureEvent(!vm.Run(script));
        for (U j=0;j<4;++j) {
            units[j].Init(1+j);
            units[j].data[3]=P(session);
            orders32::Attach(vm,units[j],names[j]);
        }
        other.data[0]=0x139f18c;
        other.data[3]=P(session);
        HookJump(0xefdfec,reinterpret_cast<void*>(RegisterCleanup));
        Call(0x108c910);
        Call(0x108c990);
        EnsureEvent(registered==3 && callbacks[0]==0x10bda70 && callbacks[1]==0x10bd9f0 &&
                    callbacks[2]==0x10bda30 && Call(0xa68420)==0x18f9694);
        U first=Word(0x18f9698);
        EnsureEvent(Word(first)==0x152acbc && Word(first+4)==0x152accc);
        EnsureEvent(Word(0x18f969c)==first+8 && Word(0x18f96a0)==first+8);
    }
    ~Original() {
        for (auto& unit:units) orders32::Detach(unit);
        Call(callbacks[2]);
        Call(callbacks[1]);
        Call(callbacks[0]);
        EnsureEvent(Word(0x152acc0)==0x139bc8c && Word(0x152acd0)==0x139bc94);
        EnsureEvent(!Word(0x18f9698) && !Word(0x18f969c) && !Word(0x18f96a0));
        Helpers();
        Word(0x18ca63c)=0;
    }
    void Start() {
        EnsureEvent(!vm.Run("result=''"));
        Call(0xa685b0);
        EnsureEvent(session[0]==0x152acc4 && session[1]==session[0]);
        EnsureEvent(session[2]==0x152acd4 && session[3]==session[2]);
    }
    void Stop() {
        Call(0xa685c0);
        EnsureEvent(session[0]==P(session) && session[1]==session[0]);
        EnsureEvent(session[2]==P(session+2) && session[3]==session[2]);
        Pause(true);
        Select({0,0,false,false});
    }
    void Select(const Step& step) {
        orders32::Selection maps[4];
        const int top=vm.Top();
        for (U j=0;j<4;++j) {
            if (step.expired) {
                maps[j].Append(0);
                continue;
            }
            for (U k=0;k<4;++k) if (step.Mask(j)&(1u<<k))
                maps[j].Append((step.other && k==1)?other.Address():units[k].Address());
        }
        Call(0xa8f3d0,{0,0,0,0,P(session)},
             {maps[0].Address(),maps[1].Address(),maps[2].Address(),maps[3].Address()});
        EnsureEvent(vm.Top()==top);
        if (step.expired) for (auto& m:maps) EnsureEvent(!m.data[2]);
    }
    void Pause(bool paused) {
        const int top=vm.Top();
        Call(0xa8f500,{0,0,0,0,P(session+2)},{U(paused)});
        EnsureEvent(vm.Top()==top);
    }
    std::string Result() { return blueprint32::Result(vm); }

    void Registry() {
        U vt[]{P(reinterpret_cast<void*>(Attach)),P(reinterpret_cast<void*>(Detach))};
        U items[28][2]{},list[4]{},out=0;
        for (U j=0;j<28;++j) {
            items[j][0]=P(vt);
            items[j][1]=j;
            U index=Position(j),place=list[1]+4*index,item=P(items[j]);
            if (index==j) Call(0xa68790,{P(&item),0,0,0,P(list)});
            else {
                EnsureEvent(Call(0xa688b0,{0,0,0,0,0,P(list)},{P(&out),place,P(&item)})==P(&out));
                EnsureEvent(out==list[1]+4*index);
            }
            U slot=Call(0xa68780,{P(list),0,index});
            EnsureEvent(slot==list[1]+4*index && Word(slot)==item);
            Record(Call(0xa68770,{0,P(list)}),Call(0xa68880,{P(list)}),Word(item+4));
        }
        U first=0,last=0,at=0;
        Call(0xa68a30,{P(&first),P(list)});
        Call(0xa688a0,{P(&last),P(list)});
        EnsureEvent(first==list[1] && last==list[2] && Call(0xa68d10,{P(&last),P(&first)})==28);
        Call(0xa68d00,{P(&at),P(&first)},{19});
        EnsureEvent(at==first+19*4);
        Call(0xa68d30,{P(&first),7});
        Call(0xa68d50,{P(&first),12});
        EnsureEvent(first==at);
        Call(0xa68480,{},{P(list)});
        Call(0xa684c0,{},{P(list)});
        Call(0xa68cc0,{list[1]});
    }
};

void Prepare() {
    Handler(0x147d04c,0xa67fa8,0xa67fae);
    Handler(0x144eb00,0xa682fe,0xa682eb);
    vector32::LengthError(0xa68c20);
    EnsureEvent(Call(0xa68a40)==0x3fffffff && Call(0xa68d20)==0x3fffffff);
}
} // namespace sessionevents

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    Call(0xb5ec70);
    orders32::RegisterUserUnit(true);
    sessionevents::Prepare();
    return sessionevents::Run<sessionevents::Original>(argc,argv);
}
