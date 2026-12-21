#include "script_task.h"
#include "unit_runtime.h"
#include "sim_spawn.h"
#include "../beacon_fixture.h"

namespace beacon {
using bvser32::Word;
using spawn32::Capture;
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},empty[8]{},bits=1,reply=0;
    bool terminus=false;
    static U __thiscall Lookup(Rules* r,const char* key) {
        return P(r->terminus && !std::strcmp(key,"TELEPORTATIONTERMINUS")?r->category:r->empty);
    }
    static U __thiscall Find(Rules* r,U key) {
        Check(!std::strcmp(reinterpret_cast<char*>(key+4),"target"));Show(0xf0);
        return r->reply;
    }
    Rules():vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));methods[15]=P(reinterpret_cast<void*>(Find));
        category[4]=P(&bits);category[5]=category[4]+4;
    }
};
struct Original {
    script32::State vm;
    Rules rules;
    U sim[0xb70/4]{},s=P(sim),map[0x1570/4]{},bp[0x940/4]{0x135aef0},target[0x940/4]{0x135aef0};
    U db[0x50/4]{},head=P(db)+0x18,army[8]{},handles[12]{};
    unsigned short samples[17*17]{};
    U heights[4]{P(samples),17,17};
    unsigned char costs[256]{},regions[256]{};
    U cost[4]{0x100010,256,0,P(costs)},region[4]{0x100010,256,0,P(regions)};
    U costRef[2]{P(cost),100},regionRef[2]{P(region),100};
    U grids[5]{0,P(handles),P(handles+6),P(handles+6),P(handles+12)},manager=P(grids);
    Original() {
        Check(!vm.Run(script));
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(map);
        Word(s+0x8dc)=P(vm.wrapper);Word(s+0x92c)=P(&manager);Word(s+0x9cc)=P(db);
        Word(head)=Word(head+4)=head;
        for (U i=0;i<17*17;++i) samples[i]=unsigned(i*7+15);
        map[0]=P(heights);
        for (U i=0;i<6;++i) { handles[i]=P(regionRef);handles[i+6]=P(costRef); }
        Word(P(bp)+0x28c+24)=15;
    }
    ~Original() { Word(0x18ca52c)=0; }
    void Test(const Input& d) {
        std::memset(costs,d.cost,sizeof costs);std::memset(regions,d.region,sizeof regions);
        rules.reply=d.found?P(target):0;rules.terminus=d.terminus;
        std::memcpy(reinterpret_cast<void*>(P(bp)+0x290),d.named?"target":"",d.named?7:1);
        Word(P(bp)+0x28c+20)=d.named?6:0;
        Word(P(bp)+0x24c)=Raw(d.range);
        unit32::Unit owner,prior,current,passenger;
        U u=owner.Obj(),v=prior.Obj(),w=current.Obj(),child=passenger.Obj();
        U headDirty=s+0xae8;
        Word(headDirty)=Word(headDirty+4)=headDirty;
        for (U a:{u,v,w,child}) {
            Word(a+0x19c)=P(bp);Word(a+0x1ac)=s;Word(a+0x1b0)=P(army);
            Word(a+0x198)=a==u?1:a==v?2:a==w?3:4;
        }
        for (U a:{u,child}) {
            Call(0x4fb060,{},{a+8});unit32::SetupEntity(a+8,true);
            scripttask32::Attach(vm,a+8,a==u?"actor":"passenger");
        }
        Word(u+0xb0)=Word(u+0xb8)=Raw(2);
        Word(u+0x90)=0x31|(d.old?4:0);
        Word(v+0xb0)=Raw(-4);Word(v+0xb4)=Raw(d.range);Word(v+0xb8)=Raw(9);
        Word(v+0x18c)=d.old==2?0x100:0;Word(v+0x1a8)=d.old==3?0x100:0;
        U p=Call(0x6a7240,{},{u}),q=Call(0x6a7240,{},{w});
        Word(u+0x864)=p;Word(w+0x864)=q;
        if (d.old) Call(0x6a6a90,{0,p},{v});
        U before[3]{};
        Show(Call(0x6a6c00,{0,p})==v);Show(Call(0x6a6c10,{0,p})&255);
        Call(0x6a6b50,{0,p},{P(before)});
        for (U word:before) Show(word);
        Show(Word(u+0x90));
        if (d.stored) {
            U out[2]{};
            Call(0x630920,{p+0x60},{P(out),child});
        }
        Capture::Install(w);
        U ok=Call(0x6a6730,{0,p},{Raw(d.point[0]),Raw(d.point[1]),Raw(d.point[2])});
        Show(ok&255);Show(Capture::calls);
        if (Capture::calls) {
            auto& c=Capture::last;
            Check(c.army==P(army) && c.bp==P(target) && c.builder==u && !c.mode && c.flag24 && !c.flag25 && c.flag30);
            for (float f:c.pose) Show(Raw(f));
        }
        Show(Word(u+0x90));Show(Word(p+0x10)==v+4);Show(Word(p+0x10)==w+4);
        Show(Word(q+0x10)==u+4);Show(Word(v+0x1a8)>>8&255);
        Call(0x6a6cd0,{0,p},{1});
        Show(Word(u+0x90));Show(Word(w+0x1a8)>>8&255);Show(Word(child+0x1a8)>>8&255);
        Call(0x6a6a90,{0,q},{0});Call(0x6a6cd0,{0,q},{1});
        Check(Word(head)==head && Word(head+4)==head);
        U queue=s+0xac8,blocks=Word(queue+0x10);
        Show(Word(queue+0x1c));
        for (U i=0;i<Word(queue+0x1c);++i) Show(Word(Word(Word(blocks)+4*i)+0x190));
        for (U i=0;i<Word(queue+0x14);++i) if (U block=Word(blocks+4*i)) Call(0xbbc8a0,{},{block});
        if (blocks) Call(0xbbc8a0,{},{blocks});
        std::memset(reinterpret_cast<void*>(queue),0,32);
        Capture::Reset();
        for (U a:{u,child}) Call(0x4fb400,{},{a+8});
        Check(!vm.Top());Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace beacon
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();Call(0x1066630);Call(0x10671e0);
    int result=beacon::Run<beacon::Original>(argc,argv);
    scripttask32::Finish();return result;
}
