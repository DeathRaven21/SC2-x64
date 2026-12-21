#include "recon_target_host.h"
#include "../surface_power_fixture.h"

namespace surfacePower {
using namespace platoon32;
struct Driver : reconTarget::Original {
    skirmres::Original local;
    cmdlist32::Immediate urgent[2];
    U abilities[2][3][0x38/4]{},powers[3][0x300/4]{};
    bool visible=false;
    static U __thiscall Parse(void* catalog,Category* out,const char*) {
        out->Init();out->helper=P(catalog);
        if (static_cast<Driver*>(porder::Original::current)->visible)
            for (U j=1;j<=3;++j) out->Add(32+j);
        return P(out);
    }
    explicit Driver(Plan t) : reconTarget::Original(t.Scene()),visible(t.Enemy()) {
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        local.Add(0,0,.5f,-1.f);local.Credit(17,0,0);
        base[0x44/4]=local.m;
        if (t.Base()) platoon.At(0xfc)=P(base);
        platoon32::Assign(types[0].Obj()+8,"ucx0103");
        Word(types[0].Obj()+0x260)=Bits(300.f);
        attacker[0x44/4]=slot;
        Word(slot+0x10c)=1;Word(slot+0xc4)=Bits(300.f);
        for (U j=0;j<3;++j) {
            auto b=P(powers[j]);
            stats32::Init(At(b+0x64),Plan::Name(j));
            Word(b+0x18c)=Bits(t.Cost());
        }
        for (U i=0;i<1u+t.Pair();++i) {
            auto u=units[i?4:0].Obj();
            Word(u+0x1b0)=army;Word(u+0x154)=1;
            auto v=t.Position(i);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&v,12);
            Word(u+0x764)=P(urgent+i);urgent[i].unit=u;Word(u+0x854)=P(&dispatch);
            Word(u+0x5b8)=P(abilities[i]);Word(u+0x5bc)=P(abilities[i]+3);
            for (U j=0;j<3;++j) {
                auto info=P(abilities[i][j]);
                Word(info)=0x1361d10;Word(info+4)=P(powers[j]);
                Word(info+8)=Word(info+12)=~0u;
                Word(info+20)=t.Ready(i,j)|(U(t.Active(i))<<8);
            }
            if (i) Call(0x8421d0,{0,0,0,0,0,1},{platoon.Obj(),u});
        }
    }
    ~Driver() {
        for (auto& b:powers) stats32::Take(At(P(b)+0x64));
    }
    void RunTask(Plan t) {
        Word(root+0x40)=21;
        Check(!Call(0x9009e0,{0,root}));
        auto thread=Word(root+12);
        task=Word(thread+16);
        Check(Word(task)==0x138711c);
        Word(task+0x24)=4;
        auto v=t.Goal();
        std::memcpy(reinterpret_cast<void*>(task+0x44),&v,12);
        Word(task+0xb4)=Bits(t.AbilityTime());
        Word(task+0xc8)=t.Action();
        *reinterpret_cast<unsigned char*>(task+0x9a)=t.Attacked();
        Value(Call(0x8efd00,{0,task}));Value(Word(task+0xb4));
        while (Word(thread+16)!=task) {
            auto top=Word(thread+16);
            Check(Word(top+0x40)==actor+4);
            std::printf("%s ",At(top+0x48).c_str());
            Check(Call(0x4087a0,{thread})&255);
        }
        Value(wakes);Value(Word(db+12));
        std::vector<U> commands;
        for (auto& q:urgent) {
            Value(q.values.Size());
            for (U i=0;i<q.values.Size();++i) {
                auto c=q.values.At(i);
                blueprint32::Set(vm.Get(),reinterpret_cast<U*>(c+0x168),"data");
                blueprint32::Run(vm,"result=data.AbilityId");
                std::printf("%s ",blueprint32::Result(vm).c_str());
                Value(Word(c+0x40));
                if (std::find(commands.begin(),commands.end(),c)==commands.end()) commands.push_back(c);
            }
        }
        for (auto cmd:commands) Call(0x7f3070,{0,cmd},{1});
        Check(!Word(db+12) && !vm.Top());
    }
};
} // namespace surfacePower
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=surfacePower::Cases<surfacePower::Driver>(argc>1?std::atoi(argv[1]):420);
    porder::Finish();
    return result;
}
