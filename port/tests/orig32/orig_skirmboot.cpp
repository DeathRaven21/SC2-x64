#include "brain_life.h"
#include "vector_unwind.h"
#include "catalog_tree.h"
#include "ai_marker.h"
#include "skirm_resource.h"
#include "influence_map.h"
#include "../skirmboot_fixture.h"

namespace skirmboot {
using aibrain32::Check;
using influence32::Word;
struct Original {
    static inline Original* current;
    Trial t;
    script32::State vm;
    aibrain32::Sim sim;
    U db[10]{},resources[4]{},resvt[5]{},service=P(resvt);
    std::uint16_t samples[(side+1)*(side+1)]{};
    U heights[3]{P(samples),side+1,side+1},terrain[0x1578/4]{P(heights),0,0,0,side,side};
    marker32::Utility graphs{P(&sim)};
    U construction[13]{},index[3]{},empty[3]{};
    rulecatalog::Tree blueprints,units;
    U setup[0xc0/4]{},specs[4][0x94/4]{};
    stats32::Text groups[3]{},tags[4][2]{};
    U arms[3][0x320/4]{},brains[2][0xf8/4]{},members[3]{P(arms[0]),P(arms[1]),P(arms[2])};
    U recon[3][0x100/4]{},methods[20]{},econ[3][33]{};
    influence32::Map maps[2];

    static U __thiscall Units(void*) { return P(current->empty); }
    static U __thiscall Responses(void*) { return P(current->index); }
    static U __thiscall Lookup(void*,const stats32::Text* id) {
        std::printf("lookup(%s) ",id->c_str());
        return P(current->setup);
    }
    static U __thiscall Deposits(void*) { return P(current->resources); }
    static U __thiscall Visibility(void*,const float*,U mask) { return mask; }

    explicit Original(Trial test) : t(test) {
        current=this;
        Word(0x18ca52c)=P(&sim);
        aibrain32::Apply(vm);
        blueprint32::Run(vm,init);
        Terrain(samples);
        terrain[0x1534/4]=t.Water();
        terrain[0x1538/4]=Bits(7);
        db[6]=db[7]=P(db+6);
        sim.data[0x9cc/4]=P(db);
        sim.data[0x8d0/4]=P(terrain);
        sim.data[0x8dc/4]=P(vm.wrapper);
        sim.data[0x8d4/4]=P(&service);
        sim.data[0x8f4/4]=graphs.obj;
        sim.data[0x938/4]=P(members);
        sim.data[0x93c/4]=sim.data[0x940/4]=P(members+3);
        sim.data[0x8f0/4]=Call(0x90b950,{},{P(construction),P(&sim)});
        resvt[3]=P(reinterpret_cast<void*>(Deposits));
        sim.rules.vt[10]=P(reinterpret_cast<void*>(Units));
        sim.rules.vt[0x84/4]=P(reinterpret_cast<void*>(Responses));
        sim.rules.vt[0x98/4]=P(reinterpret_cast<void*>(Lookup));
        Call(0xb7f3f0,{P(&sim)+0x58});
        for (U k=0;k<10;++k) for (U n=0;n<t.Count(k);++n) {
            Point p=t.Marker(k,n);
            graphs.Put(k,p.x,p.y,p.z,"spot");
        }
        for (U k=0;k<t.Groups();++k) stats32::Init(groups[k],names[k]);
        setup[0x84/4]=P(groups);
        setup[0x88/4]=setup[0x8c/4]=P(groups+t.Groups());
        setup[0xa4/4]=P(items);
        setup[0xa8/4]=setup[0xac/4]=P(items+3);
        for (U i=0;i<4;++i) {
            auto* bp=specs[i];
            bp[1]=P(&sim.rules);
            bp[0x6c/4]=~0u;
            bp[0x84/4]=P(tags[i]);
            bp[0x88/4]=bp[0x8c/4]=P(tags[i]+2);
            for (U n=0;n<2;++n) stats32::Init(tags[i][n],replies[i][n]);
            blueprints.Add(std::to_string(3-i),bp);
        }
        blueprints.Finish(P(index));units.Finish(P(empty));
        methods[4]=P(reinterpret_cast<void*>(Visibility));
        methods[0x44/4]=0x67d660;
        for (U j=0;j<3;++j) {
            auto& a=arms[j];
            a[0]=0x137c9bc;
            a[2]=j;
            a[0x268/4]=P(&sim);
            a[0x270/4]=P(recon[j]);
            a[0x274/4]=P(econ[j]);
            a[0x1ec/4]=Bits(float(j*24));
            a[0x1f0/4]=Bits(float(j*16));
            std::strcpy(reinterpret_cast<char*>(P(a)+0x178),"AI");
            a[0x188/4]=2;a[0x18c/4]=15;
            recon[j][0]=P(methods);
            recon[j][0x40/4]=P(&sim);
            recon[j][0xf8/4]=t.Fog(j);
            econ[j][14]=Bits(t.Energy(j));econ[j][15]=Bits(t.Mass(j));
            for (U off:{0xe0,0x100,0x120}) Call(0x402ec0,{0,P(a)+off});
            for (U k=0;k<3;++k) if (k!=j) {
                U result[3]{};
                Call(0x404650,{0,0,0,0,k,P(result)},{P(a)+(t.Allied() && j<2 && k<2 ? 0x100:0x120)});
            }
        }
        for (U j=0;j<2;++j) {
            maps[j].Init(P(&sim),members[j]);
            arms[j][0x26c/4]=brainlife32::Construct(P(brains[j]),members[j]);
        }
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
    }
    void Counts() {
        Show(taskcounts32::Count(0x409980));Show(taskcounts32::Count(0x409ab0));
        Show(taskcounts32::Count(0x4fbff0));
    }
    U Manager(U j) const { return brains[j][0xd4/4]; }
    U Team(U j) const { return Word(Manager(j)+0x74); }
    void Start(U j) {
        blueprint32::Set(vm.Get(),brains[j]+0x20/4,"brain");
        blueprint32::Run(vm,"begin()");
        U m=Manager(j),g=sim.data[0x8f8/4];
        Check(m && Word(m)==0x138c0a4 && Word(m+0x4c)==P(brains[j]) && Word(m+0x50)==P(setup));
        Check(brains[j][0xd8/4] && Word(m+0x40) && Word(m+0x34)==0x138c0b8);
        U team=Team(j),events=Word(m+0x60);
        Check(team && Word(events+12) && g);
        Check(Word(Word(m+0x40)+0x10)==m+0x34 && !(*reinterpret_cast<unsigned char*>(m+0x48)));
        Check(Word(Word(events+12)+0x10)==events && !(*reinterpret_cast<unsigned char*>(events+0x14)));
        Check(Word(Word(events+12)+12)==Word(Word(m+0x40)+12));
        Show(Word(g+12)&255);Show(Word(g+0xa8)>>24);Show(construction[12]&255);
        Show(Word(team+16));
        for (U p=Word(team+4);p!=Word(team+8);p+=4) Show(Word(p));
        Show((Word(m+0x6c)-Word(m+0x68))/4);
        for (U p=Word(m+0x68);p!=Word(m+0x6c);p+=4) {
            U point=Word(p);
            Show(Word(point+16));Show(Word(point+20));Show(Word(point+24));
        }
        for (U i=0;i<3;++i) {
            U k=0;
            for (U p=Word(m+0x68);p!=Word(m+0x6c);p+=4)
                Word(Word(p)+0x1c)=i && (++k+t.i)%i==0;
            Point out{};
            Check(Call(0x966650,{P(&out),m},{Bits(8),Bits(-200),Bits(26)})==P(&out));
            Show(Bits(out.x));Show(Bits(out.y));Show(Bits(out.z));
        }
        Show(Call(0x976ad0,{m}));
        Show((Word(m+0x98)-Word(m+0x94))/28);
        for (U p=Word(m+0x94);p!=Word(m+0x98);p+=28) {
            Show(Word(p+16));Show(Word(p+20));Show(Word(p+24));
            Check(!Word(p+4) && !Word(p+8) && !Word(p+12));
        }
        Show((Word(events+0x38)-Word(events+0x34))/4);
        for (U p=Word(events+0x34);p!=Word(events+0x38);p+=4)
            for (U i=0;i<4;++i) if (Word(Word(p)+0x24)==P(specs[i])) Show(i);
        for (U i=0;i<4;++i) for (U k=0;k<3;++k) Show(maps[j].ScoresAt(i,k).assigned[9]);
        for (U r:{0,1}) for (U k:{0,3,8})
            Show(CallSSE(0x9548a0,{0,0,0,0,0,Word(m+0x7c)},{k,r}));
        std::printf("%s ",blueprint32::Result(vm).c_str());
        Counts();
    }
    void Compare() { Show(Team(0)==Team(1)); }
    void Close(U j) {
        U m=Manager(j),budget=Word(m+0x7c),events=Word(m+0x60);
        // The original drops its pointer vectors. Save their separately
        // allocated records so the fixture can release them afterwards.
        std::vector<U> points,responses;
        for (U p=Word(m+0x68);p!=Word(m+0x6c);p+=4) points.push_back(Word(p));
        for (U p=Word(events+0x34);p!=Word(events+0x38);p+=4) responses.push_back(Word(p));
        if ((t.i+j)%3==0) {
            Call(0x976ac0,{0,m+0x34},{1});
            brains[j][0xd4/4]=0;
        }
        brainlife32::ReleaseBrain(P(brains[j]));
        arms[j][0x26c/4]=0;
        for (U p:responses) {
            Check(!Word(p+0x18));
            Call(0xefe003,{},{p});
        }
        for (U p:points) {
            Check(!Word(p+12));
            Call(0xbbc8a0,{},{Word(p+8)});
            Call(0xefe003,{},{p});
        }
        Call(0x953670,{},{budget});Call(0xefe003,{},{budget});
        Counts();
    }
    void Finish(U j) {
        sim.data[0x920/4]=10+j;
        Call(0x408ec0,{0,brains[j][0xec/4]});
        U m=Manager(j);
        Show(Word(Team(j)+16));
        for (U p=Word(m+0x94);p!=Word(m+0x98);p+=28) {
            Show(Word(p+4));Show(Word(p+8));Show(Word(p+12));
        }
    }
    void End() {
        U g=sim.data[0x8f8/4];
        Call(0x95e4f0,{g});Call(0x95e500,{g});
        Check((Word(g+12)&255)==1 && !(Word(g+0xa8)>>24));
        Call(0x93e2c0,{g});Call(0xefe003,{},{g});
        Check(db[6]==P(db+6) && db[7]==P(db+6));
        Call(0x90b9f0,{},{P(construction)});
        for (auto& m:maps) m.Reset();
        for (auto& a:arms) for (U off:{0xe0,0x100,0x120}) Call(0x402df0,{0,P(a)+off});
        for (U k=0;k<t.Groups();++k) stats32::Take(groups[k]);
        for (auto& group:tags) for (auto& name:group) stats32::Take(name);
        Word(0x18ca52c)=0;
        current=nullptr;
    }
};
} // namespace skirmboot

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    brainlife32::Register();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    for (auto f:{0x106be30,0x1084240,0x1084260,0x1067a50,0x1067c90,0xb661b0,0x106d2a0}) Call(f);
    aibrain32::Check(Call(0x925190)==0x1577e04);
    for (auto slot:{0,1}) {
        std::uint32_t map[3]{0,Call(slot ? 0x96bcb0:0x96b8f0),0};
        auto& head=map[1];
        influence32::Word(head)=influence32::Word(head+4)=influence32::Word(head+8)=head;
        *reinterpret_cast<unsigned char*>(head+0x2d)=1;
        Call(slot ? 0x95f720:0x95f6f0,{P(map)});
        aibrain32::Check(!map[1] && !map[2]);
    }
    {
        std::uint32_t manager[0xfc/4]{};
        aibrain32::Check(Call(0x95f550,{},{P(manager)})==P(manager));
        aibrain32::Check(manager[0]==0x138c0a4 && manager[13]==0x138c0b8 && !manager[16] &&
                         !manager[18] && !manager[23] && !manager[29] && !manager[34] && !manager[40] &&
                         !manager[41] && !manager[42] && manager[43]==2 && manager[45]==1 &&
                         !manager[58] && !manager[59] && !manager[62]);
        Call(0x9605f0,{},{P(manager)});
    }
    {
        using aibrain32::Check;
        using influence32::Word;
        vector32::Cleanup(0x96daa0,{0x96db0e});
        auto newTeam=[] {
            auto p=Call(0xefe00e,{},{56});
            Check(p && Call(0x976b40,{},{p})==p);
            return p;
        };
        Call(0x96f2c0,{0});
        Call(0x96f2c0,{newTeam()});
        std::uint32_t owner=0,team=newTeam();
        Check(Call(0x96daa0,{0,P(&owner)},{team})==P(&owner));
        Check(Word(owner)==0x138c37c && Word(owner+4)==1 && Word(owner+8)==1 && Word(owner+12)==team);
        Check(!Call(0x96f000,{0,owner},{0x156774c}));
        Call(0x96efe0,{0,owner});
        Call(0x96f010,{0,owner},{1});
    }
    std::uint32_t empty[14]{};
    aibrain32::Check(Call(0x976b40,{},{P(empty)})==P(empty));
    aibrain32::Check(empty[4]==~0u && empty[5]==~0u && !empty[2] && !empty[8] && !empty[12]);
    Call(0x976d00,{0,0,0,0,P(empty)});
    return skirmboot::Run<skirmboot::Original>(argc,argv);
}
