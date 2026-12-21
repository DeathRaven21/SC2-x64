#include "blueprint_types.h"
#include "script_task.h"
#include "../fxmanager_fixture.h"

namespace fxmanager {
using namespace bvser32;
struct Original {
    U sim[0xb70/4]{0x1381b24},type,base,effect;
    Original() {
        base=bptest::Describe(0x154cdec,4);
        type=bptest::Describe(0x154cdc4,24);
        effect=Lookup(0x154c5f8);
        Check(Word(effect+8)==0x44 && Call(0x74f1c0)==type && Call(0x74f390)==base);
        Check(Word(type+16)==0x74e980 && Word(type+24)==0x74eb00);
        Check(Word(type+28)==0x74eb90 && Word(type+20)==0x74eba0);
        bptest::ReleaseType(type); bptest::ReleaseType(base);
        U pointer=Call(0x74f8b0);
        Check(pointer==bptest::Describe(0x154ce10,4));
        Check(pointer==Call(0x74f8b0));
        Slots(pointer);
        Helpers();
        Ring();
        U words[6]{},ref[2]{};
        Call(0x74e370,{P(words),P(sim)});
        Check(words[0]==0x136ffa4 && words[1]==P(sim));
        Check(Call(0x74f270,{P(words),0,0,0,P(ref)})==P(ref));
        Check(ref[0]==P(words) && ref[1]==type);
        Call(0x74e3e0,{},{P(words)});
        Call(0x74e3b0,{P(words)});
        Check(words[0]==0x136ff5c);
        Call(0x74f250,{},{0});
    }
    void Slots(U ptr) {
        U fake[17]{0x136dcd4},slot=P(fake),object[2]{slot,effect},ref[]{P(&slot),ptr},tmp[2]{},copy=0;
        U indexed=Call(0x74fc80,{0,ptr});
        Check(indexed==ptr+0x64 && indexed==Call(0x74fc90,{0,ptr}));
        Check(Call(0x74fca0,{0,indexed},{P(&slot)})==1);
        Check(Call(0x74fcb0,{0,indexed},{P(tmp),P(&slot),0})==P(tmp));
        Check(tmp[0]==slot && tmp[1]==effect);
        Call(0x74fcf0,{0,indexed},{P(&copy),P(object)});
        Check(slot==copy);
        Check(Call(0x74ff90,{slot,0,0,0,P(tmp)})==P(tmp));
        Check(tmp[0]==slot && tmp[1]==effect);
        Check(Call(0x74ffc0,{P(&slot),0,0,0,P(tmp)})==P(tmp));
        Check(tmp[0]==P(&slot) && tmp[1]==ptr);
        Check(Call(0x74ff80,{P(&slot)})==slot && Call(0x74fff0,{P(ref)})==P(&slot));

        U place=0x3333;
        Call(0x74fed0,{},{P(tmp),P(&place)});
        Check(tmp[0]==P(&place) && tmp[1]==ptr && place==0x3333);
        Call(0x74ff00,{},{P(tmp),P(&place),P(ref)});
        Check(place==slot && tmp[0]==P(&place) && tmp[1]==ptr);
        for (U f:{0x74fe00,0x74fe40}) {
            Call(f,{},{P(tmp),P(ref)});
            Check(tmp[0] && tmp[1]==ptr);
            if (f==0x74fe40) Check(Word(tmp[0])==slot);
            Call(0x74fdd0,{},{tmp[0]});
        }
        slot=0;
        Check(!Call(0x74fca0,{0,indexed},{P(&slot)}));
        reftest::Text result;
        Call(0x74fb00,{0,ptr},{P(&result),P(ref)});
        Check(result.size==4 && !std::memcmp(reftest::Data(result),"NULL",4));
        bptest::ReleaseType(ptr);
    }
    void Helpers() {
        U tmp[26]{};
        for (U i=0;i<2;++i) {
            U t=i?type:base;
            Call(0xb5cb00,{0,P(tmp)});
            tmp[0]=Word(t);
            if (i) Call(0x74e360,{P(tmp)});
            Call(i?0x74e320:0x8a2a00,{0,0,0,0,P(tmp)});
            Check(tmp[0]==0x131f4a4);
        }
        U table[26]{};
        Call(0x74fda0,{P(table)});
        for (U f:{0x74fde0,0x74fdf0}) Call(f,{P(table)});
        for (U i=18;i<24;++i) Check(table[i]==Word(0x1935198+4*i));
        Call(0x74f930,{0,0,0,0,P(table)});
        Check(table[0]==0x131f4a4);

        for (U i=0;i<3;++i) {
            U helper=i==0?0x18dc8ac:i==1?0x18dc8bc:0x18dc8d0;
            U stop=i==0?0x74e9d0:i==1?0x74eaa0:0x74ebe0;
            U start=i==0?0x74e950:i==1?0x74ea70:0x74ebb0;
            Call(stop);
            Check(Call(0x74f080+0x60*i)==helper);
            Call(0x74f0b0+0x60*i,{0,helper});
            Call(stop+48);
            Check(Call(start)==helper);
        }
        Call(0xb661b0);
    }
    static void Ring() {
        U first[2]{},second[2]{},item[17]{},end=0,it=0;
        Call(0x74efd0,{P(first)});
        Call(0x74efd0,{P(second)});
        Check((Call(0x74f000,{P(first)})&255) && (Call(0x74f1a0,{P(second)})&255));
        for (U f:{0x74eff0,0x74f1b0,0x74f1e0}) {
            Call(f,{P(&end),P(second)});
            Check(end==P(second));
        }
        Append(P(first),P(item)+0x34);
        Call(0x74f040,{P(first),0,P(&end)});
        Check(first[0]==P(first) && Call(0x74f010,{P(second)})==P(item));
        Call(0x74efe0,{P(&it),P(second)});
        Check(Call(0x74f070,{P(&it),0,P(&end)}) && Call(0x74f030,{P(&it)})==P(item));
        Call(0x74f020,{P(&it)});
        Check(!Call(0x74f070,{P(&it),0,P(&end)}));
        Call(0x74e3c0,{P(item)+0x34});
    }
    // Prebind the effects to test ring ordering independently of the
    // derived effect payloads. The active records represent pointers
    // already encountered as unowned references by another object.
    void Bind(Writer& a,U p,U t,bool active=false) {
        U ref[]{p,t};
        Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        if (active) {
            U node=0;
            Call(0xb67740,{P(ref),P(&a)+16},{P(&node)});
            Check(Word(node+12)==p && Word(node+16)==t);
            auto& slot=Word(node+20);
            Check((slot>>30)==2);
            slot-=1u<<30;
        }
    }
    void Bind(Reader& a,U p,U t,bool active=false) {
        U ref[]{p,t};
        Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
        if (active) {
            auto& state=Word(Word(P(&a)+0x1c)-4);
            Check(state==2);
            state=1;
        }
    }
    static void Append(U head,U link) {
        Word(link)=Word(head);
        Word(link+4)=head;
        Word(Word(head)+4)=link;
        Word(head)=link;
    }
    template<class A> void Transfer(A& a,Data d,bool read) {
        U host=d.HasSim() ? P(sim):0;
        U manager=Call(0x74e200,{},{host});
        U m=manager,owner[2]{},items[15][17]{},pending[2]{P(pending),P(pending)};
        Bind(a,P(sim),Lookup(0x153feb4));
        for (U j=d.Count();j>0;--j) {
            items[j][0]=0x136dcd4;
            Bind(a,P(items[j]),effect,!d.Expired(j));
        }
        if (read && d.Existing()) Append(manager+8,P(items[0])+0x34);
        for (U j=1;j<=d.Count();++j) {
            U ring=read ? P(pending):manager+(d.Expired(j)?16:8);
            Append(ring,P(items[j])+0x34);
        }

        switch (d.i%8) {
        case 0:
            if (read) {
                U nil=manager;
                Check(Call(0x88fba0,{P(owner),0,0,0,0,P(&a)},{P(&m)})==P(&a));
                Check(m && m!=manager);
                Check(Call(0x88fba0,{P(owner),0,0,0,0,P(&a)},{P(&nil)})==P(&a) && !nil);
            } else {
                Check(Call(0x88fc10,{P(owner),m},{P(&a)})==P(&a));
                Check(Call(0x88fc10,{P(owner),0},{P(&a)})==P(&a));
            }
            break;
        case 1:
            if (read) Call(0xb66560,{type,0,0,0,P(&a)},{m,0});
            else Call(0xb66df0,{P(&a),0,0,0,type},{m,0});
            break;
        case 2: Call(read?0x74eb90:0x74eba0,{},{P(&a),m,0,0}); break;
        case 3: case 4: case 5: {
            const U address[]{0x74f2a0,0x74f560,0x74ff60};
            U f=address[d.i%8-3];
            if (read) Call(f,{P(&a),m}); else Call(f+16,{m,P(&a)});
            break;
        }
        case 6: {
            if (read) {
                U made[6]{};
                Call(0x74eb00,{},{P(&a),0,0,P(made)});
                Check(made[0] && Word(made[0]+4)==host && made[1]==type && made[4]==1);
                Call(0x74f250,{},{made[0]});
                Call(0x74ecc0,{},{m,P(&a)});
            } else {
                U state=0;
                Call(0x74ea30,{0,m,0,0,0,P(&a)},{P(&state)});
                Check(state==1);
                Call(0x74ec40,{m,P(&a)});
            }
            break;
        }
        default:
            if (read) {
                for (;;) {
                    U value=~0u;
                    Check(Call(0x74f320,{P(owner),0,0,0,0,P(&a)},{P(&value)})==P(&a));
                    if (!value) break;
                    Call(0x74e3c0,{value+0x34});
                    Append(m+8,value+0x34);
                }
            } else {
                for (U j=1;j<=d.Count();++j) if (!d.Expired(j))
                    Check(Call(0x74f2c0,{P(owner),P(items[j])},{P(&a)})==P(&a));
                Check(Call(0x74f2f0,{P(owner),P(&a)})==P(&a));
            }
            break;
        }
        Check(Word(m)==0x136ffa4 && Word(m+4)==host);
        U link=Word(m+12);
        if (read && d.Existing()) {
            Check(link==P(items[0])+0x34);
            link=Word(link+4);
        }
        for (U j=1;j<=d.Count();++j) if (!d.Expired(j)) {
            Check(link==P(items[j])+0x34 && Word(Word(link)+4)==link);
            link=Word(link+4);
        }
        Check(link==m+8);
        if (read) {
            Check(Word(m+20)==m+16);
            for (U j=1;j<=d.Count();++j) {
                U entry=Word(P(&a)+0x18)+20*(1+d.Count()-j);
                Check(Word(entry)==P(items[j]) && Word(entry+16)==2);
            }
        }
        for (U j=read&&d.Existing()?0:1;j<=d.Count();++j) Call(0x74e3c0,{P(items[j])+0x34});
        Check(Word(m+12)==m+8 && Word(m+20)==m+16 && pending[0]==P(pending));
        if (m!=manager) Call(0x74f250,{},{m});
        Call(0x74f250,{},{manager});
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,{i},false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,{i},true); }
    }
};
} // namespace fxmanager

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    for (auto f:{0x10776e0,0x1077700,0x1077730,0x1077770,0x107fdd0,0x1080960,0x1080980,0xb661b0}) Call(f);
    int code=anires::Run<fxmanager::Original>(argc>1?std::atoi(argv[1]):512,"fxmanager32.tmp");
    for (auto f:{0x10ac3b0,0x10ac350,0x10b2800,0x10b27a0,0x10ac2b0,0x10ac280,0x10ac250,0x10ac1f0}) Call(f);
    scripttask32::Finish();
    return code;
}
