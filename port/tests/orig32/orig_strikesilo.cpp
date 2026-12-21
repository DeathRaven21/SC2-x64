#include "cmdr_host.h"
#include "unit_weapon.h"
#include "spatial_entities.h"
#include "influence_map.h"
#include "../strike_silo_fixture.h"

namespace strikeSilo {
using namespace platoon32;
struct Driver : cmdr::Original {
    Case t;
    skirmres::Original local;
    rulecatalog::Tree bases,flags;
    Platoon peer;
    U peerRoot[0x44/4]{};
    struct Launcher {
        U silo[0x40/4]{},attack[0xb0/4]{0x1367f84},bp[2][0x150/4]{},weapons[2]{};
        weaponunit32::Weapon weapon[2];
    } launcher[4];
    U enemy[0x308/4]{0x137c9bc,0,1},armies[3]{army,P(enemy),army},enemies=2,allies=4;
    U reconTable[20]{},recon=P(reconTable),shape[19]{};
    std::uint16_t elevation[129*129]{};
    std::uint8_t region[128*128]{},cost[128*128]{};
    struct Grid { std::uint16_t w=128,h=128;U pad=0,origin=0;const std::uint8_t* data; };
    Grid r{128,128,0,0,region},c{128,128,0,0,cost};
    U rv=P(&r),cv=P(&c),ptrs[16]{},paths[5]{0,P(ptrs),P(ptrs+8),P(ptrs+8),P(ptrs+16)},address=P(paths);
    influence32::Map influence;
    spatial32::Space space{128,128};
    static U __thiscall Blip(void*,U u) { return u; }
    static U __thiscall Parse(void* obj,Category* out,const char* name) {
        const auto& plan=static_cast<Driver*>(porder::Original::current)->t;
        out->Init();out->helper=P(obj);
        if (plan.Matches(name)) out->Add(36);
        return P(out);
    }
    explicit Driver(Case plan) : cmdr::Original(cmdr::Scenario{4}),t(plan) {
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        SetMap();
        base[0x44/4]=local.m;
        for (U key:{0,1}) local.Credit(t.Local(key),8,key);
        if (t.Base()) bases.Add("INITIAL",base);
        bases.Finish(P(strategy)+0x54);
        flags.Add("NukesSpotted",t.Spotted()?reinterpret_cast<void*>(1):nullptr);
        flags.Finish(P(strategy)+0x80);
        strategy[0xac/4]=3;
        Word(army+0x1f4)=t.Rush()?30:0;
        Word(Word(platoon.At(0x38))+0x28)=1;
        if (t.Merge()) {
            peer.Init(world,"peer","AI","pattern");
            peer.At(0x34)=sim;peer.At(0x128)=army;peer.At(0x100)=P(peerRoot);
            peerRoot[0x40/4]=15;peer.At(0x12c)|=1u<<24;
        }
        for (int j=0;j<4;++j) {
            auto u=units[j].Obj();
            Word(u+0x18c)=t.Alive(j)?0:256;
            auto start=t.Start();
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&start,12);
            Word(u+0x738)=t.Allowed(j)?~0u:0;
            Word(types[j].Obj()+0x260)=Bits(t.Range());
            auto& a=launcher[j];
            Word(u+0x848)=t.Missing(j)?0:P(a.attack);
            a.attack[0x40/4]=u;
            a.attack[0x90/4]=P(a.weapons);a.attack[0x94/4]=P(a.weapons+2);
            auto* silo=a.silo;
            Check(Call(0x68de30,{},{P(silo)})==P(silo));
            Word(u+0x860)=P(silo);silo[1]=u;
            for (int k=0;k<2;++k) {
                auto* bp=a.bp[k];
                bp[0x134/4]=U(t.Offensive(j,k))|(U(t.Defensive(j,k))<<8);
                bp[0x90/4]=Bits(t.Cost(j,k,0));bp[0x94/4]=Bits(t.Cost(j,k,1));
                auto gun=a.weapons[k]=a.weapon[k].Obj();
                Word(gun+0x48)=P(bp);Word(gun+0x10c)=1;Word(gun+0xc4)=Bits(t.Range());
                silo[5+k*3]=gun;silo[6+k*3]=k?t.Ammo(j):t.AntiAmmo(j);silo[7+k*3]=5;
            }
            if (t.Busy(j)) Check(Call(0x68daf0,{0,P(silo)},{U(j%2+1)})&255);
            if (j) Call(0x8421d0,{0,0,0,0,0,1},{t.Merge() && j==3?peer.Obj():platoon.Obj(),u});
        }
        Word(root+0x40)=15;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);Check(Word(task)==0x13878c0);
        Value(platoon.At(0x12c)>>24);Value(Word(task+0x40));Value(Word(task+0x44));
    }
    void SetMap() {
        heights[0]=P(elevation);heights[1]=heights[2]=129;map[4]=map[5]=128;
        Word(sim+0x928)=P(&space);Word(sim+0x92c)=P(&address);
        for (int i=0;i<8;++i) {ptrs[i]=P(&rv);ptrs[i+8]=P(&cv);}
        std::memset(region,1,sizeof region);
        if (t.Blocked()) std::memset(cost,255,sizeof cost);
        for (int i=0;i<129*129;++i) elevation[i]=i%247;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        Word(army+0x108)=P(&allies);Word(army+0x10c)=P(&allies)+4;
        Word(army+0x128)=P(&enemies);Word(army+0x12c)=P(&enemies)+4;
        influence.Init(sim,army);
        for (int i=0;i<16;++i) influence.ScoresAt(i,1).observed[9]=t.Economy(i);
        influence.ScoresAt(0,2).observed[6]=t.Friendly();
        reconTable[19]=P(reinterpret_cast<void*>(Blip));Word(army+0x270)=P(&recon);
        U u=units[4].Obj();
        Word(u+0x1b0)=P(enemy);Word(u+0x18c)=0;
        Word(u+0xdc)=Bits(t.Incomplete()?.5f:1.f);
        Word(types[4].Obj()+0x524)=Bits(t.StructureMass());
        auto p=t.Target();
        Point bounds[]{{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}},zero{};
        auto e=u+8;
        space.Add(e,0x100);
        std::memcpy(reinterpret_cast<void*>(e+0x24c),bounds,sizeof bounds);
        struct { Point p;float radius; } sphere{p,.875f};
        Word(e+0x1d4)=Call(0x531110,{0,P(&sphere),P(&zero)},{P(shape)});
        space.Update(e,&p,bounds);
    }
    int Step() {
        int result=Call(0x8fdc00,{0,task});
        Value(result);Value(Word(task+0x24));Value(Word(task+0x44));
        Value(result==-1?0:Word(task+0x48));Value(result==-1?0:Word(task+0x4c));
        Value(Word(units[3].Obj()+0x888)==platoon.Obj());
        peer.At(0x12c)&=0xffffff;
        Report();
        return result;
    }
    void Finish() {
        peer.At(0x100)=0;
        Close();
        space.Remove(units[4].Entity());
        for (auto& a:launcher) Call(0x68dea0,{0,P(a.silo)},{0});
        influence.Reset();
        U digest[4]{};Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (auto v:digest) Value(v);
    }
};
} // namespace strikeSilo

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    Call(0x10677f0);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    int result=strikeSilo::Cases<strikeSilo::Driver>(argc>1?std::atoi(argv[1]):1024);
    porder::Finish();
    return result;
}
