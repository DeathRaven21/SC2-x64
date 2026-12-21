#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "entity_catch.h"
#include "../mobileprops_fixture.h"

namespace mobileprops {
using aibrain32::Word;
using stats32::Text;
struct Driver {
    script32::State vm;
    U sim[0xb70/4]{},task[0xe4/4]{},destroyed[8][4]{},blocks[8]{};
    rules32::Rules rules{0x3c};
    category32::Category reclaimable{},immune{};
    buildcheck::World world;
    buildcheck::Blueprint target,type,other,data[4];
    unit32::Unit builder,units[4];
    U props[count][0x300/4]{},shapes[count][19]{};
    Text ids[2]{};
    static inline Driver* current=nullptr;
    static U __thiscall Lookup(void*,const char* name) {
        if (!std::strcmp(name,"RECLAIMABLE")) return P(&current->reclaimable);
        Check(!std::strcmp(name,"INVULNERABLE"));
        return P(&current->immune);
    }
    static void Assign(Text& t,const char* s) {
        std::strcpy(t.small,s);
        t.size=std::strlen(s);
        t.capacity=15;
    }
    static void Name(buildcheck::Blueprint& bp,const char* s) {
        Assign(*reinterpret_cast<Text*>(bp.Obj()+8),s);
    }
    void Run(U n) {
        current=this;
        blueprint32::Run(vm,Script(n));
        rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        sim[0x8cc/4]=P(&rules);
        sim[0x8dc/4]=P(vm.wrapper);
        sim[0x928/4]=world.Obj();
        sim[0xae8/4]=sim[0xaec/4]=P(sim)+0xae8;
        for (U i=0;i<8;++i) blocks[i]=P(destroyed[i]);
        sim[0xad8/4]=P(blocks);
        sim[0xadc/4]=8;
        reclaimable.Init();
        immune.Init();
        reclaimable.Add(61);
        immune.Add(62);
        Name(target,"site");Name(type,"SitE");Name(other,"other");
        target.data[0x5c/4]=13;
        target.data[0xdc/4]=0xf0404;
        Assign(ids[0],"new");Assign(ids[1],"rebuild");
        target.data[0x56c/4]=P(ids);
        target.data[0x570/4]=P(ids+(n%13 ? 2:0));
        Word(builder.Obj()+0x1ac)=P(sim);
        blueprint32::Get(P(vm.wrapper),builder.words+0x28/4,"builder");
        for (U j=0;j<4;++j) {
            data[j].data[0x5c/4]=61+j;
            auto& u=units[j];
            world.Add(u,(n+j)%4 ? type:other);
            Word(u.Obj()+0x18c)=256*((n+j)%7==0)+((n+j)%3!=0);
            auto p=Position(n,j);
            p.y=site.y;
            if (j==2 && n%3) p.x+=.001f;
            world.Update(u,p);
        }
        for (U j=0;j<count;++j) {
            U p=P(props[j]);
            unit32::SetupEntity(p);
            Word(p)=0x137bf74;
            Word(p+0x1a4)=P(sim);
            blueprint32::Get(P(vm.wrapper),props[j]+0x20/4,("p"+std::to_string(j)).c_str());
            Word(p+0x194)=data[Ordinal(n,j)].Obj();
            Word(p+0xd4)=Bits(Fraction(n,j));
            auto pos=Position(n,j);
            auto bounds=buildcheck::Bounds(pos);
            std::memcpy(reinterpret_cast<void*>(p+0x24c),&bounds,sizeof bounds);
            Vector3 zero{};
            struct { Vector3 center;float radius; } shape{pos,.875f};
            Word(p+0x1d4)=Call(0x531110,{0,P(&shape),P(&zero)},{P(shapes[j])});
            world.grid.Add(p,0x200);
            world.grid.Update(p,&pos,&bounds);
        }
        world.Sync();
        task[0x1c/4]=builder.Obj();task[0x20/4]=P(sim);
        task[0x80/4]=target.Obj();
        std::memcpy(task+0x84/4,&site,sizeof site);
        U match=Call(0x6c12f0,{0,0,0,0,0,P(task)});
        std::printf("%d ",match?int((match-P(units))/sizeof(units[0])):-1);
        if (n%17==0) Call(0x664000,{P(task)+0xbc,P(props)});
        task[0x4c/4]=Bits(-3);
        Call(0x6c1520,{},{P(task)});
        Call(0x6c1a80,{0,0,0,0,P(task)});
        Call(0x807400,{0,P(props)},{n%2 ? builder.Entity():0,P("direct"),Bits(float(n%10))});
        auto retained=task[0xbc/4];
        std::printf("%d %x ",retained?int((retained-4-P(props))/sizeof(props[0])):-1,task[0x4c/4]);
        for (auto& p:props)
            std::printf("%d",*reinterpret_cast<bool*>(P(p)+0x2e4)*2+*reinterpret_cast<bool*>(P(p)+0x1a1));
        std::printf(" %u %s\n",sim[0xae4/4],blueprint32::Result(vm).c_str());
        Check(!vm.Top());
        Call(0x664000,{P(task)+0xbc});
        for (auto& p:props) {
            world.grid.Remove(P(p));blueprint32::Release(p+0x20/4);
        }
        for (auto& u:units) world.grid.Remove(u.Entity());
        blueprint32::Release(builder.words+0x28/4);
        reclaimable.Reset();immune.Reset();
        current=nullptr;
    }
};
} // namespace mobileprops
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    entitycatch32::CheckHandler(0x1450534,0x8080e4,0x8080ac);
    return mobileprops::Run<mobileprops::Driver>(argc>1?std::atoi(argv[1]):256);
}
