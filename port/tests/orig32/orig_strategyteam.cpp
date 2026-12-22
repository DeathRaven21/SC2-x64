#include "strategy_team.h"

namespace strategyteam {
using namespace strategy32;
using namespace strategy32::teams;
struct Original {
    static void Register() {
        Redirect();
        for (U f:{0xb5d550,0xb5dff0,0xb5e800,0x1066fe0,0x1067000}) Call(f);
        teams::Register();
        bptest::Describe(0x1566330,16);
        bptest::Describe(0x156796c,16);
        bptest::Describe(0x156798c,32);
        bptest::Describe(0x15679b8,16);
        bptest::Describe(0x1567a10,16);
        bptest::Describe(0x156774c,56);
        Require(Call(0x94a6f0)==armies && Call(0x97b470)==alerts);
        Require(Call(0x978d00)==alert && Call(0x978d20)==pick);
        for (U t:{armies,pick,alert,picks,alerts,team}) bptest::ReleaseType(t);
        for (U f:{0x977840,0x977980,0x977bb0}) {
            U t[27]{};
            Call(0xb5cb00,{0,P(t)});
            t[0]=Word(f==0x977840?pick:f==0x977980?alert:team);
            Call(f,{0,0,0,0,P(t)});
            Require(t[0]==0x131f4a4);
        }
        U temp[27]{};
        Call(0x9779c0,{P(temp)});
        Require(temp[3]==1);
        for (U f:{0x977bf0,0x978a90,0x978aa0}) Call(f,{P(temp)});
        Require(temp[3]==1 && temp[18]==0x979640 && temp[20]==0x9796c0 &&
                temp[21]==0x9796e0 && temp[23]==0x979740);
        Team placed{};
        U ref[2]{};
        Call(0x9796e0,{},{P(ref),P(&placed)});
        Require(ref[0]==P(&placed) && ref[1]==team && placed.leader==~0u && placed.target==~0u);
        Call(0x979740,{},{P(&placed)});
    }
    static void Finish() {
        teams::Finish();
        for (U f:{0x10b91e0,0x10b9210,0x10b7e90}) Call(f);
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        auto* p=Create();
        p->Fill(d);
        for (auto* v:{p->enemies.words,p->warnings.words}) {
            bool warning=v==p->warnings.words;
            for (U addr=v[1];addr!=v[2];addr+=warning?32:16) {
                U ref[2]{};
                Require(Call(warning?0x9798e0:0x9798b0,{addr,0,0,0,P(ref)})==P(ref));
                Require(ref[0]==addr && ref[1]==(warning?alert:pick));
            }
        }
        auto extra=d.Alert<Alert>(43);
        U owner[2]{},shared[]{P(p),0},empty[2]{};
        Vector<Pick> scratch;
        Call(0x977d20,{scratch.Addr()});
        {
            Writer a(f);
            Regs writer{};
            writer.edi=P(&a);
            auto start=std::ftell(f);
            Call(0x977c40,{},{P(&a),P(p),0,0});
            Call(0x9779f0,{},{P(&a),P(&extra),0,0});
            Require(std::ftell(f)==start);
            if (i&1) Call(0x97ade0,writer,{P(p),1});
            else a.Write(team,p);
            Call(0x974310,{P(shared),P(owner)},{P(&a)});
            Call(0x974750,{P(shared),P(owner),0,0,0,P(&a)});
            Call(0x974310,{P(empty),P(owner)},{P(&a)});
            if (i&1) {
                Call(0x94b580,writer,{p->members.Addr(),P(owner)});
                Call(0x97b1e0,writer,{p->warnings.Addr(),P(owner)});
                Call(0x97b160,writer,{P(&extra.air),P(owner)});
                Call(0x97ac70,writer,{P(&extra),1});
            } else {
                Call(0x94b9c0,{},{P(&a),p->members.Addr(),P(owner)});
                Call(0x97b430,{},{P(&a),p->warnings.Addr(),P(owner)});
                Call(0x97b3c0,{},{P(&a),P(&extra.air),P(owner)});
                Call(0x979fa0,{},{P(&a),P(&extra),P(owner)});
            }
            a.Write(picks,&scratch);
        }
        Delete(p);
    }
    void Read(FILE* f,U i) {
        Sample d{i},old{i+13};
        auto* p=Create();
        p->Fill(old);
        Alert extra=old.Alert<Alert>(61);
        Vector<U> indices;
        Call(0x977cf0,{indices.Addr()});
        List<Alert> warnings;
        List<Pick> scratch;
        U owner[2]{},one[2]{},two[2]{},empty[2]{},air=9;
        {
            Reader a(f);
            auto start=std::ftell(f);
            Call(0x977c20,{},{P(&a),P(p),0,0});
            Call(0x9779d0,{},{P(&a),P(&extra),0,0});
            Require(std::ftell(f)==start);
            p->Check(old,old.Targets());
            old.Check(extra,61);
            if (i&1) Call(0x97ad40,{P(&a),P(p)},{1});
            else a.Read(team,p);
            Call(0x974140,{P(owner),P(one),0,0,P(&a)});
            Call(0x974740,{P(owner),P(two)},{P(&a)});
            Call(0x975ae0,{},{P(&a),P(empty),P(owner)});
            if (i&1) {
                Call(0x94b4f0,{P(&a)},{indices.Addr(),P(owner)});
                Call(0x97b1a0,{P(&a)},{warnings.Addr(),P(owner)});
                Call(0x97b120,{P(&a)},{P(&air),P(owner)});
                Call(0x97abb0,{P(&a),P(&extra)},{1});
            } else {
                Call(0x94b990,{0,0,0,0,P(&a)},{indices.Addr(),P(owner)});
                Call(0x97b400,{0,0,0,0,P(&a)},{warnings.Addr(),P(owner)});
                Call(0x97b390,{0,0,0,0,P(&a)},{P(&air),P(owner)});
                Call(0x979f70,{0,0,0,0,P(&a)},{P(&extra),P(owner)});
            }
            scratch.Resize(picks,4);
            a.Read(picks,&scratch);
            scratch.CheckSize(picks,0);
        }
        Require(one[0] && one[0]==two[0] && one[1] && one[1]==two[1] && !empty[0] && !empty[1]);
        p->Check(d,old.Targets());
        auto* other=reinterpret_cast<Team*>(two[0]);
        other->Check(d,0);
        Call(0x975c90,{P(one)});
        Require(!one[0] && !one[1]);
        other->Check(d,0);
        Call(0x975c90,{P(two)});
        d.Check(extra,43);
        Require(air==extra.air);
        indices.CheckSize(armies,d.Members());
        warnings.CheckSize(alerts,d.Alerts());
        for (U j=0;j<d.Members();++j) Require(indices.At(armies,member,j)==d.Member(j));
        for (U j=0;j<d.Alerts();++j) d.Check(warnings.At(alerts,alert,j),j);
        bptest::Lexical(armies,indices.Addr());
        bptest::Lexical(alerts,warnings.Addr());
        bptest::Lexical(picks,p->enemies.Addr());
        Call(0x977d30,{0,0,0,0,indices.Addr()});
        Call(0x977de0,{0,0,0,0,p->enemies.Addr()});
        Call(0x977f60,{0,0,0,0,p->warnings.Addr()});
        p->enemies.CheckSize(picks,0);
        p->warnings.CheckSize(alerts,0);
        Delete(p);
    }
};
} // namespace strategyteam
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simarmy::Cases<strategyteam::Original>(argc>1 ? std::atoi(argv[1]):512,"strategyteam32.tmp");
}
