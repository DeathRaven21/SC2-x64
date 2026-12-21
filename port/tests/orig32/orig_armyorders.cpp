#include "ability_runtime.h"
#include "script_task.h"
#include "../armyorders_fixture.h"

namespace armyorders {
using modifiers::Word;
using modifiers::Byte;
using modifiers::Literal;
struct Rules {
    U* table;
    U bp[3][0x380/4]{};
    static U __thiscall Find(Rules* self,const reftest::Text* name) {
        auto k=Lookup(std::string(reftest::Data(*name),name->size));
        return k<3?P(self->bp[k]):0;
    }
    explicit Rules(const Sample& d) {
        static U methods[40]{};
        methods[39]=P(reinterpret_cast<void*>(Find));table=methods;
        for (U i=0;i<3;++i) {
            U b=P(bp[i]);
            Word(b+0x5c)=i;Literal(b+0x304,paths[i]);Byte(b+0x2c2)=(d.enabled>>i)&1;
        }
    }
};
struct Original {
    script32::State vm;
    unit32::Unit units[7];
    Rules rules;
    U simRaw[0xb70/4]{},armyRaw[0x350/4]{},sim=P(simRaw),army=P(armyRaw);
    U sets[3][10]{},members[3][8]{},armies[1]{army};
    explicit Original(const Sample& d) : rules(d) {
        Word(army)=0x137c9bc;Word(army+0x268)=sim;
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x920)=d.tick;Word(sim+0x938)=P(armies);Word(sim+0x93c)=P(armies+1);
        Word(army+0x218)=Word(army+0x21c)=Word(army+0x224)=army+0x228;
        Word(army+0x220)=army+0x228+60;
        Word(army+0x2f4)=P(sets);Word(army+0x2f8)=P(sets+d.sets);
        Check(!vm.Run(script));
        for (U i=0;i<7;++i) {
            auto e=units[i].Entity();
            Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
            Word(units[i].Obj()+0x198)=d.id[i];
            scripttask32::Attach(vm,e,actors[i]);
        }
        for (U i=0;i<d.sets;++i) {
            sets[i][2]=P(members[i]);sets[i][3]=P(members[i]+d.size[i]);
            for (U j=0;j<d.size[i];++j) members[i][j]=units[d.member[i][j]].Entity();
        }
    }
    void Global(U obj,const char* name) {
        Call(0x46f8c0,{},{vm.Get(),P(name)});
        Call(0x46f450,{0,obj},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
    }
    void Add(U slot,U id) {
        U name[7]{},lua[5]{};Literal(P(name),slots[slot]);Global(P(lua),settings[id]);
        Call(0x810af0,{0,army},{P(name),P(lua)});
        Call(0x41f710,{0,P(lua)});
    }
    void Find(U slot) {
        U name[7]{};Literal(P(name),slots[slot]);
        U item=Call(0x810d40,{0,0,0,0,army},{P(name)});
        Show(item?(item-Word(army+0x218))/60:~0u);
    }
    void ShowSlots() {
        U first=Word(army+0x218),count=(Word(army+0x21c)-first)/60;
        Show(count);
        for (U i=0;i<count;++i) {
            U item=first+i*60;
            Show(Word(Word(item+4)+0x5c));Show(Word(item+8));Show(Word(item+12));
            Show(Word(item+16));Show(Byte(item+20));Show(Byte(item+21));
            Show(Word(item+52));Show(Word(item+56));
        }
    }
    void Issue(U type,U sender,U who,U target,U id) {
        U command[8]{type,who,target};Global(P(command)+12,calls[id]);
        Word(sim+0x954)=sender;
        Call(0x87ccb0,{0,sim},{P(command)});
        Call(0x41f710,{0,P(command)+12});
        Check(!vm.Top());
    }
    void Finish() {
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        Call(0x621500,{0,0,0,0,army+0x218});
        for (auto& u:units) Call(0x4fb400,{},{u.Entity()});
    }
};
} // namespace armyorders

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=armyorders::Cases<armyorders::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}
