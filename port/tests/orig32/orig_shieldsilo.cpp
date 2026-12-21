#include "recon_target_host.h"
#include "influence_map.h"
#include "../shield_silo_fixture.h"

namespace shieldSilo {
using namespace platoon32;
struct Driver : reconTarget::Original {
    U silo[16]{},armies[3]{army,P(enemy),army},allies=4;
    std::uint16_t elevation[129*129]{};
    std::uint8_t region[128*128]{},cost[128*128]{};
    struct Grid { std::uint16_t w=128,h=128;U pad=0,origin=0;const std::uint8_t* data; };
    Grid r{128,128,0,0,region},c{128,128,0,0,cost};
    U rv=P(&r),cv=P(&c),ptrs[16]{},paths[5]{0,P(ptrs),P(ptrs+8),P(ptrs+8),P(ptrs+16)},address=P(paths);
    influence32::Map influence;
    static U __thiscall Parse(void* obj,Category* out,const char* name) {
        Check(!std::strcmp(name,"STRUCTURE SHIELD"));
        std::printf("S");
        out->Init();out->helper=P(obj);
        for (int i=1;i<N;++i) out->Add(32+i);
        return P(out);
    }
    explicit Driver(Case t) : reconTarget::Original(t.Scene()) {
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        heights[0]=P(elevation);heights[1]=heights[2]=129;map[4]=map[5]=128;
        Word(sim+0x92c)=P(&address);
        for (int i=0;i<8;++i) {ptrs[i]=P(&rv);ptrs[i+8]=P(&cv);}
        std::memset(region,1,sizeof region);
        if (t.Blocked()) std::memset(cost,255,sizeof cost);
        for (int i=0;i<129*129;++i) elevation[i]=i%247;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        Word(army+0x108)=P(&allies);Word(army+0x10c)=P(&allies)+4;
        Word(army+0x120)=0;bits=2;enemy[2]=1;
        Word(army+0x1f4)=t.Rush()?30:0;
        influence.Init(sim,army);
        for (int i=0;i<2;++i) influence.ScoresAt(i,1).observed[9]=t.Economy(i);
        influence.ScoresAt(0,2).observed[6]=t.Friendly();
        bp[0x134/4]=t.Armed();bp[0x94/4]=Bits(t.Cost(true));bp[0x90/4]=Bits(t.Cost(false));
        Word(slot+0x10c)=1;Word(slot+0xc4)=Bits(t.Range());
        Word(types[0].Obj()+0x260)=Bits(t.Range());
        Word(actor+0x738)=t.Allowed()?~0u:0;
        Point p{8,4,8};std::memcpy(reinterpret_cast<void*>(actor+0xb0),&p,12);
        for (int i=1;i<N;++i) Word(units[i].Obj()+0xdc)=Bits(i>t.Complete()?.5f:1.f);
        Check(Call(0x68de30,{},{P(silo)})==P(silo));
        silo[1]=actor;silo[8]=slot;silo[9]=t.Full()?2:0;silo[10]=2;
        Word(actor+0x860)=P(silo);
        if (t.Busy()) Check(Call(0x68daf0,{0,P(silo)},{2})&255);
        Word(root+0x40)=13;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);Check(Word(task)==0x1387938);
        Value(Word(task+0x40));Value(Word(task+0x44));
        Value(Word(task+0x48)==actor+4);Value(Word(task+0x50)==slot+0x14);
        Word(actor+0x18c)=t.Destroyed()?0x100:0;
    }
    int Step() {
        int result=Call(0x8ff580,{0,task});
        Value(result);Value(Word(task+0x24));
        Report();
        return result;
    }
    void Finish() {
        Close();
        Check(!Word(slot+0x14));
        Call(0x68dea0,{0,P(silo)},{0});
        influence.Reset();
        U digest[4]{};Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (auto v:digest) Value(v);
    }
};
} // namespace shieldSilo

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=shieldSilo::Cases<shieldSilo::Driver>(argc>1?std::atoi(argv[1]):768);
    porder::Finish();
    return result;
}
