#include "cmdr_host.h"
#include "spatial_entities.h"
#include "../platoon_power_fixture.h"

namespace power {
using namespace platoon32;
struct Driver : cmdr::Original {
    U owner[0x320/4]{},foe[0x320/4]{0x137c9bc,0,1};
    U armies[3]{0,P(foe),P(owner)},bit=2;
    U visibility[21]{},recon=P(visibility);
    spatial32::Space space{256,256};
    skirmres::Original local;
    unit32::Unit enemies[Slots];
    U count;
    U abilities[4][0x38/4]{},definitions[4][0x300/4]{};
    cmdlist32::Immediate urgent;

    static U __thiscall Seen(U obj,U) { return obj; }
    static U __thiscall Parse(void* catalog,Category* out,const char* text) {
        std::printf("(%s) ",text);
        out->Init();out->helper=P(catalog);out->Add(33);
        return P(out);
    }
    explicit Driver(Case s) : cmdr::Original(cmdr::Scenario{s.Mode()==8?13:4}),count(s.Count()) {
        std::memcpy(owner,world.army,sizeof(world.army));
        army=P(owner);brain[0x34/4]=army;platoon.At(0x128)=army;Word(actor+0x1b0)=army;
        owner[0x128/4]=P(&bit);owner[0x12c/4]=P(&bit)+4;
        owner[0x270/4]=P(&recon);visibility[19]=P(reinterpret_cast<void*>(Seen));
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        Word(sim+0x928)=P(&space);rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        local.Add(0,0,.5f,-1.f);local.Credit(17,0,0);base[0x44/4]=local.m;
        auto pos=s.Center();
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&pos,12);
        platoon32::Assign(types[0].Obj()+8,s.Name());
        Word(actor+0x764)=P(&urgent);urgent.unit=actor;Word(actor+0x854)=P(&dispatch);
        Word(actor+0x5b8)=P(abilities);Word(actor+0x5bc)=P(abilities+4);
        for (int i=0;i<4;++i) {
            auto info=P(abilities[i]),bp=P(definitions[i]);
            Word(info)=0x1361d10;Word(info+4)=bp;
            Word(info+8)=Word(info+12)=~0u;
            Word(info+20)=U(s.Enabled(i))|(U(s.Active())<<8);
            stats32::Init(At(bp+0x64),s.Ability(i));
            Word(bp+0x18c)=Bits(s.Cost());
        }
        for (U i=0;i<count;++i) {
            auto e=enemies[i].Entity();
            Word(e+0x1a8)=P(foe);Word(e+0x1a4)=sim;Word(e+0x190)=i+15;
            Word(e+0x194)=types[1].Obj();Word(e+0x14c)=1;
            auto v=s.Spot(i);
            std::memcpy(reinterpret_cast<void*>(e+0xa8),&v,12);
            Point box[]={{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}};
            space.Add(e,0x100);space.Update(e,&v,box);
        }
    }
    ~Driver() {
        for (U i=0;i<count;++i) space.Remove(enemies[i].Entity());
        for (auto& bp:definitions) stats32::Take(At(P(bp)+0x64));
        army=P(world.army);platoon.At(0x128)=army;
        brain[0x34/4]=army;Word(actor+0x1b0)=army;
    }
    void RunUses(Case s) {
        Call(0x909c40,{0,actor},{root});
        if (s.Mode()==6) Word(actor+0x880)=0;
        if (s.Mode()==7) Word(actor+0x18c)=256;
        if (s.Mode()==8) Pending(1);
        auto thread=Word(root+12);
        while (auto top=Word(thread+16)) {
            if (top==root) break;
            Check(Word(top+0x40)==(s.Mode()==8?0:actor+4));
            std::printf("%s ",At(top+0x48).c_str());
            Value(Word(top+0x90));Value(Word(top+0x94));Value(Word(top+0x98));
            auto result=Call(0x909820,{0,top});
            Value(result);Value(Word(top+0x24));
            if (!result) {
                if (s.Mode()==9) Word(actor+0x18c)=256;
                if (s.Mode()==11) for (auto& a:abilities) a[5]=0;
                Value(Call(0x909820,{0,top}));
            }
            Check(Call(0x4087a0,{thread})&255);
        }
        Value(wakes);Value(urgent.values.Size());
        for (U i=0;i<urgent.values.Size();++i) {
            auto c=urgent.values.At(i);
            blueprint32::Set(vm.Get(),reinterpret_cast<U*>(c+0x168),"data");
            blueprint32::Run(vm,"result=data.AbilityId");
            std::printf("%s ",blueprint32::Result(vm).c_str());
            Value(Word(c+0x9c));Value(Word(c+0xa0));
            Call(0x7f3070,{0,c},{1});
        }
    }
};
} // namespace power
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=power::Cases<power::Driver>(argc>1?std::atoi(argv[1]):720);
    porder::Finish();
    return result;
}
