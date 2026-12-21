#include "platoon_order_host.h"
#include "influence_map.h"
#include "unit_weapon.h"
#include "../neural_inputs_fixture.h"

namespace forceTest {
using namespace platoon32;
struct Vector {
    U proxy=0,*begin=data,*end=data+3,*cap=data+40,data[40]{1,2,3};
    void Report() {
        Value(U(end-begin));
        for (U* p=begin;p!=end;++p) Value(*p);
    }
};
struct Original : porder::Original {
    Scenario q;
    U bit=2,armies[3]{0,0,army},weapons[2*N]{};
    U bps[2*N][0x100/4]{},attacks[N][0xb0/4]{};
    weaponunit32::Weapon guns[2*N];
    std::vector<std::uint16_t> elevation=std::vector<std::uint16_t>(129*129);
    influence32::Map influence;
    UnitSet group;
    static U __thiscall Parse(void* rules,Category* out,const char* name) {
        Check(!std::strcmp(name,exclude));
        out->Init();out->helper=P(rules);
        auto& s=static_cast<Original*>(current)->q;
        for (int j=0;j<N;++j) if (s.Excluded(j)) out->Add(32+j);
        return P(out);
    }
    static U __thiscall Lookup(void*,const char* name) {
        if (!std::strcmp(name,"COMMAND")) return P(&current->capture);
        Check(!std::strcmp(name,"UPGRADEMODULE"));
        return P(&current->empty);
    }
    explicit Original(Scenario scenario) : porder::Original(Trial{0}),q(scenario) {
        rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        Word(army+0x128)=P(&bit);Word(army+0x12c)=P(&bit)+4;
        heights[0]=P(elevation.data());heights[1]=heights[2]=129;
        map[4]=map[5]=128;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        influence.Init(sim,army);
        for (int i=0;i<16;++i)
            for (int j=0;j<10;++j) influence.ScoresAt(i,1).observed[j]=q.Score(i,j);
        blueprint32::Run(vm,script);
        for (int j=0;j<N;++j) {
            if (q.Upgrade(j)) empty.Add(32+j);
            if (q.Commander(j)) capture.Add(32+j);
            U unit=units[j].Obj(),bp=types[j].Obj();
            scripttask32::Attach(vm,unit+8,q.Script(j));
            if (q.Member(j)) {
                U result[2]{};
                Call(0x630920,{P(&group)},{P(result),unit});
            }
            Word(unit+0x758)=q.Mobile(j)?unit:0;
            Word(unit+0x18c)=q.Dead(j)?256:0;
            Word(unit+0x94)=Bits(q.Health(j));
            Word(unit+0xdc)=Bits(q.Done(j));
            Word(unit+0x318)=q.State(j)?(1<<14):0;
            Word(unit+0x690+0x68)=Bits(q.Build(j));
            Word(unit+0x690+0x70)=Bits(q.Repair(j));
            Word(bp+0x760)=Bits(q.Speed(j));
            Word(bp+0x524)=Bits(q.Mass(j));Word(bp+0x520)=Bits(q.Energy(j));
            U* a=attacks[j];
            a[0]=0x1367f84;a[0x40/4]=unit;
            a[0x90/4]=P(weapons+2*j);a[0x94/4]=P(weapons+2*j+2);
            if (q.Armed(j)) Word(unit+0x848)=P(a);
            for (int k=j*2;k<j*2+2;++k) {
                U gun=weapons[k]=guns[k].Obj();
                bps[k][0xfc/4]=U(q.Shots(k));
                Word(gun+0x48)=P(bps[k]);Word(gun+0x54)=unit;
                Word(gun+0xb0)=Bits(q.Damage(k));
                Word(gun+0xbc)=Bits(q.Rate(k));
                Word(gun+0xc4)=Bits(q.Radius(k));
                Word(gun+0x7c)=q.Flags(k);Word(gun+0x10c)=q.Enabled(k);
            }
        }
    }
    ~Original() {
        for (auto& unit:units) Call(0x4fb400,{},{unit.Entity()});
        influence.Reset();
    }
    void Compare() {
        for (auto& unit:units) Value(CallSSE(0x691e10,{},{unit.Entity()}));
        auto center=q.Center();
        Vector points;
        points.end=points.begin+6;
        Call(0x691590,{platoon.Obj(),P(&points)},{P(&center),Bits(q.Range())});
        Check(points.end-points.begin==3);
        for (int i=0;i<3;++i) Value(points.data[i]);
        Call(0x691690,{P(&points)});
        Check(points.end==points.begin);
        Vector own,other,input;
        for (int layer:layers) {
            // By-value set with a private linked-list sentinel and borrowed
            // storage. The original tears down its stack copy before return.
            U links[2]{P(links),P(links)};
            Call(0x690010,{0,0,0,0,0,P(&other)},
                 {platoon.Obj(),U(layer),16,Bits(q.Scale()),P(links),P(links),
                  group.start,group.end,group.capacity,group.start,0,0,0,0});
            Check(other.end-other.begin==15 && links[0]==P(links) && links[1]==P(links));
            *other.end++=Bits(float(q.i%3));
            *other.end++=Bits(float(q.i%7));
            Call(layer==16?0x690dc0:layer==1?0x690a80:0x691100,{P(&own),0,0,0,P(&input)},
                 {platoon.Obj(),P(&center),Bits(q.Range()),P(&other),P(&group)});
            for (auto* data:{&other,&own,&input}) data->Report();
        }
        Check(!vm.Top());
    }
};
} // namespace forceTest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    int result=forceTest::Cases<forceTest::Original>(argc,argv);
    porder::Finish();
    return result;
}
