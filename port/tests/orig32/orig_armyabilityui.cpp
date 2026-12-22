#include "army_ability.h"
#include "blueprint.h"
#include "../armyabilityui_fixture.h"

namespace abilityui {
using bvser32::Word;
static void Borrow(stats32::Text& out,const char* name) {
    out.size=U(std::strlen(name));
    if (out.size<16) {
        out.capacity=15;
        std::memcpy(out.small,name,out.size+1);
    } else {
        out.capacity=out.size;
        out.heap=const_cast<char*>(name);
    }
}
struct Original {
    U view[0x500/4]{},army[0x2c0/4]{},slots[2]{P(army),0};
    U defs[5][0x378/4]{};
    army32::AbilityInfo entries[5]{};
    script32::State script;
    Original() {
        Word(0x18ca63c)=P(view);
        view[0x408/4]=P(slots);
        view[0x40c/4]=P(slots+2);
        army[0x210/4]=P(entries);
        for (U j=0;j<5;++j) {
            Borrow(*reinterpret_cast<stats32::Text*>(defs[j]+2),blueprints[j]);
            auto& item=entries[j];
            item.vt=0x13602b0;
            item.bp=P(defs[j]);
            Borrow(item.name,names[j]);
        }
        Call(0x500e80,{0x1528294,0,0,0,0,P(script.wrapper)});
    }
    ~Original() { Word(0x18ca63c)=0; }
    void Test(const Trial& q) {
        view[0x474/4]=U(q.tick);
        view[0x4c0/4]=q.focus;
        army[0x214/4]=P(entries+q.count);
        for (U j=0;j<q.count;++j) {
            auto& item=entries[j];
            item.activation=q.Activation(j);
            item.cooldown=q.Cooldown(j);
            item.state=(q.index+j)%4;
            item.enabled=(q.index+j)&1;
            item.uses=q.Uses(j);
            item.maxUses=q.Limit(j);
            defs[j][0x2a4/4]=(q.index+j)%3;
            auto delay=q.Delay(j),wait=q.Wait(j);
            std::memcpy(defs[j]+0x2ac/4,&delay,4);
            std::memcpy(defs[j]+0x2b0/4,&wait,4);
        }
        blueprint32::Run(script,probe);
        std::puts(blueprint32::Result(script).c_str());
    }
};
} // namespace abilityui
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    for (unsigned f:{0x1066560,0x108e150,0x108e160}) Call(f);
    return abilityui::Run<abilityui::Original>(argc,argv);
}
