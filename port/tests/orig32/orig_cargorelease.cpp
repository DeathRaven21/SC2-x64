#include "script_task.h"
#include "unit_runtime.h"
#include "build_occupancy.h"
#include "../cargorelease_fixture.h"
#include <vector>

namespace cargorelease {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static int __cdecl Move(void* to,U n,const void* src,U size) {
    Check(size<=n);std::memmove(to,src,size);return 0;
}
static void __thiscall Kill(U e,U other,const char* reason,float amount) {
    Check(!amount && !std::strcmp(reason,other?"Damage":""));
    Byte(e+0x185)=1;
    Show(0x100+Word(e+0x190)+(other?0x10:0));
}
static void __thiscall AbortMove(U,bool value) { Show(0x300+value); }
static void __thiscall Event(U,U value) { Show(0x200+value); }
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},empty[8]{},bits=0;
    static U __thiscall Lookup(Rules* r,const char* key) {
        return P(!std::strcmp(key,"COMMAND")?r->category:r->empty);
    }
    Rules():vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=category[4]+4;
    }
};
struct Original {
    script32::State vm;
    occupancy::Spatial space;
    Rules rules;
    U sim[0xb70/4]{},s=P(sim),bp[5][0x940/4]{},army[0x200/4]{0x137c9bc},rng[628]{};
    U db[0x50/4]{},head=P(db)+0x18,queue[12]{},thread[15]{};
    U bone[34]{P("Root")},skel[12]{0,0,0,P(bone),P(bone+34)},pose[10]{0,0,P(skel)},actor[4]{P(pose)};
    std::vector<U> indexes=std::vector<U>(5*0x28080/4);
    U layers[2]{5,P(indexes.data())},planner=P(layers),stats[16]{Bits(.75f)};
    Original() {
        for (U i=0;i<5;++i) Call(0xb58b20,{0,layers[1]+i*0x28080});
        Word(s+0x930)=P(&planner);
        Check(!vm.Run(script));
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(space.map);
        Word(s+0x8dc)=P(vm.wrapper);Word(s+0x924)=P(rng);Word(s+0x928)=space.Object();
        Word(s+0x9cc)=P(db);Word(head)=Word(head+4)=head;
        space.map[4]=space.map[5]=16;
    }
    ~Original() { Word(0x18ca52c)=0; }

    void Test(const Trial& t) {
        rules.bits=t.command;
        space.Begin(t);Call(0x411580,{t.seed,0,P(rng)});
        unit32::Unit units[5];
        U agents[4][0x108/4]{};
        U u=units[4].Obj(),m[5][0x1f0/4]{},children[4]{};
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        for (U j=0;j<5;++j) {
            U a=units[j].Obj(),e=a+8,b=P(bp[j]);
            Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
            scripttask32::Attach(vm,e,names[j]);
            Word(b)=0x135aef0;Word(b+0x5c)=j;
            std::memcpy(&Word(b+0xdc),&t.primary,16);
            Word(a+0x19c)=b;Word(a+0x1ac)=s;Word(a+0x1b0)=P(army);Word(a+0x198)=t.Id(j);
            Word(a+0x48)=P(thread);Word(a+0x75c)=P(queue);
            Word(a+0x154)=j==4 && t.air?16:1;Word(a+0xa0)=Bits(1);
            Word(a+0xb0)=Bits(2.f+3*j);Word(a+0xb4)=Bits(6);Word(a+0xb8)=Bits(4.f+j);
            Word(a+0x200)=U(-1);Word(a+0x318)=0xc00;Word(a+0x868)=Bits(3);
            Byte(b+0x2d6)=t.fly>>j&1;Byte(a+0x18d)=t.dead>>j&1;Byte(a+0x1a9)=t.destroyed>>j&1;
            m[j][0]=a;m[j][0x7c/4]=m[j][0x80/4]=1;
            if (t.motion>>j&1) {
                Word(a+0x758)=P(m[j]);
                if ((t.seed>>j)&1) {
                    U nav=P(agents[j]);
                    Word(a+0x768)=nav;
                    Word(nav+8)=P(stats);Byte(nav+0xa0)=1;
                    Call(0xb58af0,{nav+0xb4});
                    Word(nav+0xd0)=nav;
                    Call(0xb41a00,{0,0,0,0,nav},{planner});
                    std::memcpy(&Word(a+0xa0),t.rotation,16);
                }
            }
        }
        Word(u+0x1e8)=Word(u+0x1ec)=P(children);Word(u+0x1f0)=P(children+4);
        std::memcpy(&Word(u+0xa0),t.rotation,16);
        U p=Call(0x6a7240,{},{u});
        Word(u+0x864)=p;Word(u+0x82c)=P(actor);
        U methods[]{P(reinterpret_cast<void*>(Event))},listener[]{P(methods),p+4,p+4};
        Word(p+4)=Word(p+8)=P(listener+1);
        if (t.seed&8) {
            U launch[3][5]{{7},{U(-1)},{8}};
            Word(p+0x148)=P(launch);Word(p+0x14c)=Word(p+0x150)=P(launch+3);
            Word(u+0x1b4)=Bits(1);Word(u+0x1c4)=Bits(3);Word(u+0x1c8)=Bits(5);Word(u+0x1cc)=Bits(7);
            for (U j=0;j<4;++j) {
                U a=units[j].Obj(),tmp[2]{};
                Word(P(bp[j])+0x7f8)=j+1;
                Call(0x630920,{p+0x88},{P(tmp),a});Word(p+0x30)+=j+1;
                Call(0x630920,{p+0xe8},{P(tmp),a});
                Call(0x6a5fc0,{0,p},{a});
                Show(Word(p+0x30));Show(Word(p+0x2c));Show(Word(a+0x77c)==u+4);
                Show(Call(0x6a66c0,{0,p},{a})&1);
            }
            U copy[10]{},removed[10]{};
            Check(Call(0x6a6440,{0,p},{P(copy)})==P(copy));
            for (U r=copy[2];r!=copy[3];r+=4) Show(Word(Word(r)+0x190));
            for (U j=0;j<3;++j) {
                U a=units[j].Obj();
                if (t.seed>>(j+4)&1) {
                    U out[7]{};
                    Call(0x6a6100,{0,p},{a,P(out)});
                    for (U x:out) Show(x);
                    Show(Word(p+0x24));
                } else Call(0x6a6260,{0,p},{a});
                Show(Word(p+0x2c));Show(Word(a+0x77c)!=0);
            }
            Check(Call(0x6a6310,{0,p},{P(removed)})==P(removed));
            for (U r=removed[2];r!=removed[3];r+=4) Show(Word(Word(r)+0x190));
            Show(Word(p+0x2c));Show(Word(u+0x1e8)==Word(u+0x1ec));
            Word(p+0x148)=Word(p+0x14c)=Word(p+0x150)=0;
        }
        // One expired record, three live units and two duplicates. The vector
        // borrows stack storage for this test, so clear it before destruction.
        U records[6][4]{};
        for (U j=0;j<6;++j) {
            auto& r=records[j];r[0]=U(t.Bone(j%4));r[1]=55+j;
            if (j==2) continue;
            U a=units[j%4].Obj();
            r[2]=a+4;r[3]=Word(a+4);Word(a+4)=P(r+2);
        }
        Word(p+0xb4)=P(records);Word(p+0xb8)=Word(p+0xbc)=P(records+6);
        U navMethods[9]{},navigator=P(navMethods);
        navMethods[8]=P(reinterpret_cast<void*>(AbortMove));
        Byte(p+0x19)=t.seed>>4&1;
        for (U j=0;j<4;++j) {
            U a=units[j].Obj(),tmp[2]{};
            U record[]{u+12,0,U(t.Bone(j)),j,Bits(1),0,0,0,Bits(float(j)),0,0};
            Word(a+0x858)=P(&navigator);
            if (t.pending>>j&1) Call(0x630920,{p+0xe8},{P(tmp),a});
            if ((t.seed>>(j+6))&1) Show(Call(0x6a5420,{0,p},{a})&255);
            Show(Word(a+0x77c)==u+4);Show(Word(a+0x1f4)!=0);Show(Word(a+0x200));
            if (!Word(a+0x77c)) {
                Word(a+0x77c)=u+4;Word(a+0x780)=Word(u+4);Word(u+4)=a+0x77c;
            }
            Show(Call(0x79ea80,{0,a+8},{P(record)})&1);
            Show(Call(0x79ea80,{0,a+8},{P(record)})&1);
            Show(Word(a+0x318));
            if (U nav=Word(a+0x768)) Show(Word(nav+0xc0)>>16);
            if (t.stored>>j&1) Call(0x630920,{p+0x60},{P(tmp),a});
        }
        Call(0x6a5b80,{0,p});
        if (t.direct) {
            for (U k=0;k<2;++k) Show(Call(0x79eaf0,{0,units[0].Entity()},{u+8,t.grounded,t.preserve})&1);
            Call(0x6a48f0,{0,p},{units[0].Obj(),0});
        }
        if (t.single) Show(Call(0x6a5480,{0,p},{units[1].Obj()})&255);
        U out[10]{};
        Check(Call(0x6a56e0,{0,p},{P(out),t.dying})==P(out));
        Show((out[3]-out[2])/4);
        for (U q=out[2];q!=out[3];q+=4) Show(Word(Word(q)+0x190));
        Show(rng[624]);Show(Byte(p+0x110));Show((Word(u+0x1ec)-Word(u+0x1e8))/4);
        for (U j=0;j<4;++j) {
            U a=units[j].Obj();
            Show(Call(0x6a4b90,{0,p},{a})&1);Show(Call(0x6a5b90,{0,p},{a}));
            Show(Word(a+0x318));Show(Word(a+0x1f4)!=0);Show(Word(a+0x77c)!=0);
            Show(Word(a+0x154));Show(Byte(a+0x18d));Show(Byte(a+0x1a9));Show(Word(a+0x868));
            Show(m[j][0x78/4]);Show(m[j][0x90/4]&255);
            for (U k=6;k<12;++k) Show(m[j][k]);
            if (U nav=Word(a+0x768)) {
                for (U k:{0xc,0x10,0x14,0x2c,0x30,0x38,0xbc}) Show(Word(nav+k));
                Show(Word(nav+0xc0)>>16);if (Word(nav+0xd4)) Show((Word(nav+0xd4)-layers[1])/0x28080);
                Call(0xb41a90,{0,0,0,0,nav});
            }
        }
        Show((Word(p+0xb8)-Word(p+0xb4))/16);
        for (U r=Word(p+0xb4);r!=Word(p+0xb8);r+=16) {
            Show(Word(r));Show(Word(r+4));Show(Word(r+8)?Word(Word(r+8)+0x194):0);
        }
        for (U j=0;j<4;++j) Call(0x6a4920,{0,p},{units[j].Obj()});
        Check(Word(p+0xb8)==Word(p+0xb4));
        Word(p+0xb4)=Word(p+0xb8)=Word(p+0xbc)=0;
        Word(p+4)=Word(p+8)=p+4;
        Call(0x6a6cd0,{0,p},{1});
        Check(Word(head)==head && Word(head+4)==head);
        U q=s+0xac8,blocks=Word(q+0x10);
        Show(Word(q+0x1c));
        for (U i=0;i<Word(q+0x1c);++i) Show(Word(Word(Word(blocks)+4*i)+0x190));
        for (U i=0;i<Word(q+0x14);++i) if (U block=Word(blocks+4*i)) Call(0xbbc8a0,{},{block});
        if (blocks) Call(0xbbc8a0,{},{blocks});
        std::memset(reinterpret_cast<void*>(q),0,32);
        for (auto& a:units) Call(0x4fb400,{},{a.Entity()});
        Check(!vm.Top());Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace cargorelease
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220}) Call(f);
    HookJump(0xefde0a,reinterpret_cast<void*>(cargorelease::Move));
    HookJump(0x79aa90,reinterpret_cast<void*>(cargorelease::Kill));
    int result=cargorelease::Run<cargorelease::Original>(argc,argv);
    scripttask32::Finish();return result;
}
