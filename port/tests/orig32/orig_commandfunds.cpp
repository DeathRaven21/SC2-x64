#include "user_order.h"
#include "statvalues.h"
#include "../commandfunds_fixture.h"

namespace commandfunds {
using bvser32::Word;
static U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
static U bp[0x960/4]{};
static U __fastcall Blueprint(U) { return P(bp); }

static U __thiscall LookupAbility(const U* owner,const void*) { return owner[1]; }
struct Player {
    U vtable[40]{},rules[2]{P(vtable),0};
    orders32::Unit units[4];
    U table[9]{},weapons[4][0x150/4]{},pointers[4]{};
    U abilities[4][0x200/4]{},slots[4][14]{};
    U view[320]{},army[168]{},armies[2]{};
    Player() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        for (U p:{0xb5d550,0x10699c0,0x10699e0}) Call(p);
        vtable[39]=P(reinterpret_cast<void*>(LookupAbility));
        view[0x30/4]=P(rules);
        table[8]=P(reinterpret_cast<void*>(Blueprint));
        for (U i=0;i<4;++i) {
            units[i].Init(100+i);
            units[i].data[0x1c0/4]=P(table);
            slots[i][1]=P(abilities[i]);
            pointers[i]=P(weapons[i]);
        }
        Word(0x18f34fc)=P(slots);
        Word(0x18ca63c)=P(view);
        view[0x408/4]=P(armies);
        view[0x40c/4]=P(armies+2);
        armies[1]=P(army);
    }
    bool CanPay(const Frame& f,bool empty,bool& known,float& mass,float& energy) {
        orders32::Selection selection;
        for (U i=0;i<f.count;++i) selection.Append(units[i].Address());
        view[0x4c0/4]=f.focus==0?~0u:f.focus==1?0u:1u;
        army[0x98/4]=Bits(f.energy);
        army[0x9c/4]=Bits(f.mass);
        bp[0x660/4]=Bits(f.move);
        bp[0x8e4/4]=P(pointers);
        bp[0x8e8/4]=bp[0x8ec/4]=P(pointers+f.numWeapons);
        for (U i=0;i<f.numWeapons;++i) {
            const auto& w=f.weapons[i];
            weapons[i][0x90/4]=Bits(w.energy);
            weapons[i][0x94/4]=Bits(w.mass);
            weapons[i][0x134/4]=U(w.nuke)|(U(w.anti)<<8);
        }
        stats32::Text* source=nullptr;
        if (f.ability>=0) {
            auto* slot=abilities[f.ability];
            rules[1]=P(slot);
            slot[0x18c/4]=Bits(f.amount);
            source=reinterpret_cast<stats32::Text*>(slot+0x194/4);
            stats32::Init(*source,f.resource);
        }
        // The original destroys the by-value command name before returning.
        stats32::Text command{};
        stats32::Init(command,f.name);
        orders32::Selection none;
        known=(Call(0xbca340,{},{empty?none.Address():selection.Address(),P(&command),U(f.ability>=0),
                                  P(&mass),P(&energy)})&255)!=0;
        U a[7];
        std::memcpy(a,&command,sizeof a);
        auto result=Call(0xbc5810,{},{a[0],a[1],a[2],a[3],a[4],a[5],a[6],selection.Address(),U(f.ability)});
        if (source) stats32::Take(*source);
        return (result&255)!=0;
    }
};
} // namespace commandfunds
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return commandfunds::Run<commandfunds::Player>(argc>1?std::atoi(argv[1]):4096);
}
