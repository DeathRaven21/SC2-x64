#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../simcorelua_fixture.h"

namespace simcore {
using bvser32::Word;
static auto& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    script32::State vm;
    alignas(8) U data[0xb70/4]{},sim=P(data),db[20]{},players[3][9]{},ids[4]{};
    unit32::Unit unit,second;
    unit32::Entity prop;
    Original() {
        U first=Word(0x152933c);
        for (U f:{0x107fec0,0x107ff40,0x107ff50,0x107ff70,0x107ff80,0x107ff90,0x107ffa0,0x107ffb0,0x1080570})
            Call(f);
        for (U p=Word(0x152933c);p!=first;p=Word(p+16)) {
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(p+4)),
                reinterpret_cast<const char*>(Word(p+8)),reinterpret_cast<const char*>(Word(p+12)));
            Call(Word(Word(p)),{0,p},{P(vm.wrapper)});
        }
        Word(sim)=0x1381b24;
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(Word(vm.Get())+0x22c)=sim;
        Word(sim+0x948)=P(players);
        Word(sim+0x94c)=P(players+3);
        Call(0xb7f3f0,{sim+0x58});
        Word(sim+0x9cc)=Call(0x76cb10,{},{P(db)});
        Run(init);
        for (U i=0;i<4;++i) {
            U prefix=i==1 ? 0x20000000:i==2 ? 0x300000:0x100000;
            Call(0x76cd60,{},{P(db),P(ids+i),prefix});
            if (i==2) continue;
            U e=i==0 ? unit.Entity():i==1 ? prop.Obj():second.Entity();
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,i!=1);
            scripttask32::Attach(vm,e,i==0 ? "unit":i==1 ? "prop":"second");
            Word(e+0x190)=ids[i];
            Call(0x76cdf0,{0,P(db)},{ids[i],e});
        }
    }
    ~Original() {
        for (auto id:ids) Call(0x76cf70,{P(db)},{id});
        for (U e:{unit.Entity(),prop.Obj(),second.Entity()}) Call(0x4fb400,{},{e});
        Call(0x76cc90,{},{P(db)});
        Word(Word(vm.Get())+0x22c)=0;
        for (U off:{0x90c,0xaac}) if (Word(sim+off)) Call(0xbbc8a0,{},{Word(sim+off)});
    }
    void Run(const std::string& text) { blueprint32::Run(vm,text); }
    void Start(Sample x) {
        for (U j=0;j<3;++j) {
            players[j][0]=x.Source(j);
            players[j][8]=x.Pauses(j);
        }
        Word(sim+0x954)=x.Sender();
        Byte(sim+0x906)=x.Cheats();
        Byte(sim+0x8fc)=x.Ended();
        Byte(sim+0x8fd)=x.Stopped();
        Word(sim+0x900)=x.Paused();
        U selection=sim+0xb38,pos[2]{};
        Call(0x402ec0,{0,selection});
        x.Select(ids,[&](U id) { Call(0x404650,{0,0,0,0,id,P(pos)},{selection}); });
        Run(x.Probe(ids));
        Call(0x402df0,{0,selection});
        Check(Call(0x87f090,{0,0,0,0,P(vm.wrapper)})==1);
        Call(0x426690,{},{vm.Get(),1});
        std::printf("%s ",blueprint32::Result(vm).c_str());
    }
    void Trace() {
        Show(Word(sim+0x900));
        for (auto& p:players) Show(p[8]);
    }
    void Finish() {
        Call(0xecf870,{},{vm.Get(),P("standalone %%")});
        Check(!Call(0x87efa0,{0,0,0,0,0,P(vm.wrapper)}));
        Call(0x426690,{},{vm.Get(),1});
        for (U f:{0x87f2d0,0x87f370}) {
            Check(!Call(f,{P(vm.wrapper)}));
            Trace();
        }
        for (U p=Word(sim+0x90c);p<Word(sim+0x910);p+=4) Show(Word(p));
        for (U p=Word(sim+0xaac);p<Word(sim+0xab0);p+=sizeof(stats32::Text)) {
            Message(reinterpret_cast<stats32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Word(sim+0xab0)=Word(sim+0xaac);
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        floats::Print(digest);
        Show(vm.Top());
    }
};
} // namespace simcore

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    return simcore::Cases<simcore::Original>(argc,argv);
}
