#include "skirm_expansion.h"
#include "spatial_entities.h"
#include "unit_runtime.h"
#include "../skirmexpand_fixture.h"

namespace expansion {
struct ExpandOriginal : Original {
    Plan trial;
    spatial32::Space space{side,side};
    unit32::Unit transport;
    U events[0x5c/4]{},global[0xb0/4]{},rng[627]{},preset[0x7c/4]{},empty[3]{};
    U pool[0xc0/4]{},squad[0x60/4]{},bp[0x60/4]{},u=transport.Entity(),q=P(squad),g=P(pool);
    stats32::Text choices[3]{};
    rulecatalog::Tree catalog;
    category32::Category air{};
    unsigned char water=0;
    static ExpandOriginal& Self() { return *static_cast<ExpandOriginal*>(current); }
    static U __thiscall Empty(void*) { return P(Self().empty); }
    static U __thiscall Find(void*,const stats32::Text* name) {
        auto& d=Self();
        for (U j=0;j<3;++j) if (!_stricmp(name->c_str(),labels[j])) {
            d.preset[0x64/4]=4+j;
            d.preset[0x68/4]=Bits(.125f*j);
            return P(d.preset);
        }
        std::abort();
    }
    static U __thiscall Lookup(void*,const char* key) {
        if (!std::strcmp(key,"TRANSPORTATION")) return P(&Self().air);
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return P(&Self().category);
    }
    explicit ExpandOriginal(Plan t) : Original(t),trial(t) {
        sim.data[0x928/4]=P(&space);
        sim.data[0x920/4]=t.Tick();
        sim.data[0x924/4]=P(rng);
        sim.data[0x8f8/4]=P(global);
        global[2]=P(&sim);
        Call(0x411510,{t.Seed(),0,P(rng)});
        Call(0x9355c0,{},{P(events)});
        strategy[0x60/4]=P(events);
        strategy[0x8c/4]=t.Count();
        auto p=t.Target();
        std::memcpy(strategy+0xb8/4,&p,12);
        for (U j=0;j<2;++j) {
            managers[j][0x4c/4]=P(brains[j]);
            brains[j][0xd4/4]=P(managers[j]);
            brains[j][0x34/4]=P(others[j]);
            others[j][0x1f4/4]=90;
        }
        army[0x1f4/4]=t.NoRush() ? 1:0;
        water=*reinterpret_cast<unsigned char*>(0x18ca50d);
        *reinterpret_cast<unsigned char*>(0x18ca50d)=t.Water();
        for (U mode:{1,4}) if (t.Blocked(mode)) holders[mode]=0;
        preset[0x64/4]=4;
        catalog.Finish(P(empty));
        for (U j=0;j<3;++j) {
            stats32::Init(choices[j],labels[j]);
            sim.rules.vt[0x64/4+j]=P(reinterpret_cast<void*>(Empty));
        }
        plan[0x74/4]=P(choices);plan[0x78/4]=plan[0x7c/4]=P(choices+3);
        sim.rules.vt[0x94/4]=P(reinterpret_cast<void*>(Find));
        sim.rules.vt[0xc8/4]=P(reinterpret_cast<void*>(Lookup));
        air.Init();
        air.helper=P(&sim.rules);
        if (t.Transport()) air.Add(55);
        bp[0x5c/4]=55;
        Word(transport.Obj()+0x19c)=P(bp);
        reinterpret_cast<unsigned char*>(transport.Obj())[0x18c]=t.Unfinished();
        stats32::Init(*reinterpret_cast<stats32::Text*>(pool+0xa0/4),"armyPool");
        squad[2]=P(&u);squad[3]=squad[4]=P(&u)+4;
        pool[0x38/4]=P(&q);pool[0x3c/4]=P(&q)+4;
        if (t.Pool()) {
            army[0x2c0/4]=P(&g);
            army[0x2c4/4]=P(&g)+4;
        }
    }
    ~ExpandOriginal() {
        if (global[0x78/4]) Call(0xbbc8a0,{},{global[0x78/4]});
        Call(0x935650,{0,P(events)},{0});
        air.Reset();
        for (auto& choice:choices) stats32::Take(choice);
        stats32::Take(*reinterpret_cast<stats32::Text*>(pool+0xa0/4));
        *reinterpret_cast<unsigned char*>(0x18ca50d)=water;
    }
    void Start() {
        spec[0x64/4]=1;
        Call(0x934e20,{},{P(action)});
    }
    U Request(U j) { return Call(0x93e790,{0,P(global)},{members[j]})&255; }
    void Process(U tick,bool active,U step) {
        sim.data[0x920/4]=tick;
        if (step) army[0x1f4/4]=0;
        global[3]=active;
        Call(0x93e860,{P(global)});
    }
    void ShowState() {
        Value(global[0x84/4]);
        Value((global[0x7c/4]-global[0x78/4])/4);
        for (U p=global[0x78/4];p<global[0x7c/4];p+=4)
            for (U j=0;j<3;++j) if (Word(p)==members[j]) Value(j);
        Value(strategy[0x8c/4]); Value(rng[624]); Value(events[0x2c/4]);
        for (auto b:our) Value(Word(b+0x68)&255);
        Show(*reinterpret_cast<Point*>(strategy+0xb8/4));
    }
    void ShowBases() {
        for (U i=trial.Count();i<strategy[0x8c/4];++i) {
            U b=Base(("NewBase"+std::to_string(i)).c_str());
            Check(b && Word(b+0x48)==P(preset));
            Show(*reinterpret_cast<Point*>(b+0xa0));
            Value(Word(b+0x9c)); Value(Word(b+0x70)); Value(Word(b+0xb0)&255); Value(Word(b+0xac));
            Value((Word(b+0x88)-Word(b+0x84))/20);
            for (U r:{0,1}) {
                U budget=Word(Call(0x956ec0,{Word(b+0x44)+8,P(&r)}));
                for (U off:{8,20,32}) {
                    U head=Word(budget+off+4);
                    Value(Word(budget+off+8));
                    for (U p=Word(head);p!=head;Call(0x959b30,{0,0,P(&p)})) {
                        Value(Word(p+12));Value(Word(p+16));
                    }
                }
            }
        }
    }
};
} // namespace expansion

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    bases32::Register();
    spatial32::Prepare();
    return expansion::ExpandCases<expansion::ExpandOriginal>(argc,argv);
}
