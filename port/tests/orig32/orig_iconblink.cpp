#include "spatialtree.h"
#include "bvser.h"
#include "../iconblink_fixture.h"

namespace iconblink {
using bvser32::Word;
using tree::Check;
using floats::Bits;
// A real UserEntity runs the full update below. Substitute only the unit
// discriminator and status notifications to avoid requiring the Lua HUD.
static U __thiscall AsUnit(U* entity) { return P(entity); }
static U count,id,hp;
static void __thiscall Notify(U* entity) {
    ++count;
    id=entity[0x1a8/4];
    hp=entity[0x64/4];
}

void Original(const Sample& s) {
    U context[0x580/4]{},entity[0x720/4]{},data[0x120/4]{};
    U owner[3][0x180/4]{},owners[3]{};
    for (U i=0;i<3;++i) { owner[i][0]=i; owners[i]=P(owner[i]); }
    context[0x408/4]=P(owners);
    auto* db=context+0x68/4;
    Call(0x532a30,{},{P(db)});
    Call(0x532bf0,{0,128,0,0,P(db)},{128});
    for (U i=db[1];i!=db[2];i+=4) if (Word(i)) tree::Original::InitMasks(tree::Ptr(Word(i)));
    context[0x474/4]=s.start;
    context[0x4c0/4]=s.owner;
    U constant[4]{s.id,0,0,0};
    Check(Call(0xaab1e0,{0,P(constant)},{P(entity),P(context)})==P(entity));
    Check(entity[0x180/4]==owners[s.owner]);
    const U original=entity[0];
    U table[20]{};
    for (U i=0;i<20;++i) table[i]=Word(original+4*i);
    if (s.unit) table[3]=P(reinterpret_cast<void*>(AsUnit));
    table[0x48/4]=table[0x4c/4]=P(reinterpret_cast<void*>(Notify));
    entity[0]=P(table);
    Call(0x6099c0,{},{P(data)});
    count=id=hp=0;
    for (const auto& beat:s.beat) {
        context[0x4c0/4]=beat.focus;
        data[0x1c/4]=Bits(beat.health);
        data[0x20/4]=Bits(s.beat[0].health);
        Call(0xaabb80,{0,P(entity)},{P(data)});
        Print(entity[0x64/4]);
        Print(entity[0x40/4]);
        Print(count);Print(id);Print(hp);
        ++context[0x474/4];
    }
    entity[0]=original;
    Call(0xaab3f0,{0,P(entity)});
    Call(0x621170,{},{P(data)});
    Call(0x532ae0,{},{P(db)});
}
} // namespace iconblink

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x106af80);
    Call(0x106af60);
    return iconblink::Run(argc,argv,iconblink::Original);
}
