#include "ai_occupancy.h"
#include "classic_locale.h"
#include "../pathoccupancy_fixture.h"

namespace pathoccupancy {
struct Original {
    buildcheck::World world;
    U sim[0x940/4]{},army[2]{},formation=0;
    buildcheck::Blueprint bp[2];
    unit32::Unit units[2];
    U collision[19]{};
    Original() {
        sim[0x928/4]=world.Obj();
        world.storage[0]=P(sim);
        for (int i=0;i<2;++i) world.Add(units[i],bp[i]);
    }
    ~Original() { for (auto& u:units) world.grid.Remove(u.Entity()); }
    void Run(const Sample& s) {
        for (int i=0;i<2;++i) {
            auto& a=s.a[i];auto& u=units[i];
            auto* v=u.words;
            auto flag=[&](U at,B value) { *reinterpret_cast<B*>(u.Obj()+at)=value; };
            placement::Footprint fp{a.x,a.z,15,a.flags,0,-50,50};
            std::memcpy(bp[i].data+0xdc/4,&fp,16);
            *reinterpret_cast<B*>(bp[i].Obj()+0x2d6)=a.air;
            bp[i].data[0xb0/4]=floats::Bits(a.x*.75f);
            v[0x1ac/4]=P(sim);v[0x198/4]=a.id;v[0x154/4]=a.layer;
            flag(0x18d,a.dead);flag(0x1a9,a.destroyed);
            v[0x318/4]=a.state;
            v[0x79c/4]=a.guard ? units[1-i].Obj()+4:0;
            v[0x774/4]=a.related ? units[1-i].Obj()+4:0;
            v[0x78c/4]=a.build ? units[0].Entity()+4:0;
            v[0x890/4]=a.leader ? units[a.leader-1].Obj()+4:0;
            v[0x758/4]=a.mobile ? P(units):0;
            v[0x864/4]=a.transport ? P(units):0;
            flag(0x9af,a.attached);flag(0x9ae,a.naval);
            v[0x1b0/4]=P(army+(s.enemy ? i:0));
            v[0x88c/4]=s.same ? P(&formation):0;
            v[0x898/4]=a.rank;v[0x8a4/4]=floats::Bits(a.score);
            world.Update(u,a.p);
            std::memcpy(v+0xb0/4,&a.p,12);
            std::memcpy(v+0xcc/4,&a.p,12);
            if (a.moving) std::memset(v+0xcc/4,0,12);
            std::memcpy(v+0xa0/4,a.q,16);
        }
        world.Sync();
        auto a=units[0].Obj(),b=units[1].Obj();
        Vector3 zero{};
        if (s.shape==1) Call(0x531320,{P(&s.box),0,0,0,P(collision),P(&zero)});
        if (s.shape==2) {
            gpg::Sphere sphere{s.box.center,s.box.extent.x};
            Call(0x531110,{0,P(&sphere),P(&zero)},{P(collision)});
        }
        units[1].words[0x1dc/4]=s.shape ? P(collision):0;
        if (s.shape) Call(bvser32::Word(*collision),{0,P(collision)},{b+0x254});
        U leader=Call(0x705530,{0,0,0,0,a,b});
        Print(U(leader==a ? 1:leader==b ? 2:0));
        Print(Call(0x799280,{0,b}));
        Print(Call(0x79bc10,{a,0,0,0,0,b})&255);Print(Call(0x79bc10,{b,0,0,0,0,a})&255);
        Print(Call(0x79bc50,{b,a})&255);
        Print(Call(0x79bc50,{a,b})&255);
        U hit[]{13,0,floats::Bits(7)};
        auto box=s.box;
        box.center=s.target;
        Print(Call(0x761700,{0,0,P(&box),0,P(hit),b+8})&255);
        Print(hit[0]);Print(U(hit[1]==b+8));Print(hit[2]);
        for (U mode=0;mode<3;++mode) {
            U cell=7|(7<<16);
            Print(Call(0x7058f0,{0,0,0,0,b,a},{mode})&255);
            Print(Call(0x83d230,{0,P(&cell)},{world.Obj(),a,mode})&255);
            U p=a+0xb0,last=10|(7<<16);
            Print(Call(0x83d5f0,{},{world.Obj(),a,p,p,mode})&255);
            Print(Call(0x83d5f0,{},{world.Obj(),a,p,P(&s.target),mode})&255);
            Print(Call(0x83d5f0,{},{world.Obj(),a,P(&s.target),p,mode})&255);
            Print(Call(0x83d890,{0,P(&cell),a,0,0,P(&cell)},{world.Obj(),mode})&255);
            Print(Call(0x83d890,{0,P(&cell),a,0,0,P(&last)},{world.Obj(),mode})&255);
        }
        Print(Call(0x7011a0,{0,a,0,0,P(&s.target)})&255);
    }
};
} // namespace pathoccupancy
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    buildcheck::Prepare();
    Call(0x10677f0);
    Call(0x107e890);
    return pathoccupancy::Run<pathoccupancy::Original>(argc,argv);
}