#include "strategy_budget.h"
#include "command_list.h"
#include "economy.h"
#include "pointer_slot.h"

namespace strategybudget {
using namespace strategy32;
using namespace strategy32::budgets;

struct Original {
    static void Register() {
        Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        econ32::Register();
        for (U f:{0xb5d550,0xb5dff0,0xb5e800,0x1084240,0x1084260}) Call(f);
        for (U f:{0x953170,0x9532c0,0x956860}) {
            U slot=Call(f);
            U index=f==0x953170?0:f==0x9532c0?1:2;
            U methods[][2]={{0x953200,0x95b7c0},{0x953290,0x9532a0},{0x956830,0x956840}};
            Require(Word(slot+12)==methods[index][0] && Word(slot+16)==methods[index][1]);
            Call(f+0x30);
            Require(Word(slot+4)==slot+4 && Word(slot+8)==slot+4);
            Require(slot==Call(f));
            Call(f+0x60);
            Require(Word(slot+4)==slot+4 && Word(slot+8)==slot+4);
        }
        strategy32::budgets::Register();
        // Reinstall through each concrete serializer helper and check
        // the callbacks used by the subsequent archive operations.
        for (U p:{0x18e9a34u,0x18e9aacu,0x18e9b24u}) {
            U install=Word(Word(p));
            Require(install==(p==0x18e9a34 ? 0x957430u:p==0x18e9aac ? 0x957490u:0x957aa0u));
            Call(install,{0,p});
        }
        Require(Word(budget+0x18)==0x953200 && Word(budget+0x50)==0x95b7c0);
        Require(Word(budget+0x1c)==0x953290 && Word(budget+0x14)==0x9532a0);
        Require(Word(reservation+0x1c)==0x956830 && Word(reservation+0x14)==0x956840);
        bptest::Describe(0x1566c38,52);
        bptest::Describe(0x1566c64,20);
        bptest::Describe(0x1566c90,4);
        Budget records[3]{};
        for (auto& r:records) r.vt=0x138bbc0;
        bptest::TestPointerSlot(ptr,budget,records,0x95b5d0,0x95b5e0,0x95c7d0);
        bptest::Describe(0x1566cc0,12);
        bptest::Describe(0x1566d68,12);
        for (U t:{budget,ptr,reservation,values,links}) bptest::ReleaseType(t);
        U temp[26]{};
        Call(0x953160,{P(temp)});
        Require(temp[3]==1);
        Call(0x956800,{P(temp)});
        Call(0x958ce0,{P(temp)});
        Call(0x958cf0,{P(temp)});
        U place[5]{},ref[2]{};
        Call(temp[18],{},{P(ref)});
        Require(ref[0] && ref[1]==reservation);
        Call(temp[20],{},{ref[0]});
        Call(temp[21],{},{P(ref),P(place)});
        Require(ref[0]==P(place) && ref[1]==reservation);
        Call(temp[23],{},{P(place)});
        Require(Call(0x95df10)==values);
    }
    static void Finish() { strategy32::budgets::Finish(); }
    void Write(FILE* f,U i) {
        Sample d{i};
        Budget* first=Create(),*second=Create();
        first->Fill(d);
        second->Fill({i+27});
        U targets[]{0,P(first),P(second)};
        Tree map{};
        Call(0x956e90,{0,0,0,0,P(&map)});
        for (U j=0;j<d.Links();++j) map.Budget(j)=targets[d.Pick(j)];
        U r[]={d.Reservation(),Bits(d.Value(42)),Bits(d.Value(43)),Bits(d.Value(44)),Bits(d.Value(45))};
        U owner[2]{},ref[2]{};
        Require(Call(0x95b840,{P(r),0,0,0,P(ref)})==P(ref));
        Require(ref[0]==P(r) && ref[1]==Lookup(0x1538ffc));
        Require(Call(0x95bb40,{P(r),0,0,0,P(ref)})==P(ref));
        Require(ref[0]==P(r) && ref[1]==reservation);
        Call(0x95b7f0,{P(second),0,0,0,P(ref)});
        Require(ref[0]==P(second) && ref[1]==budget);
        {
            Writer a(f);
            cmdlist32::Bind(a,false,P(first),budget);
            Regs w{};
            w.edi=P(&a);
            if (i%3==0) a.Write(budget,first);
            else if (i%3==1) Call(0x95b830,{P(first),0,0,0,0,P(&a)});
            else Call(0x95c9b0,w,{P(first)});
            if (i&1) a.Write(links,&map);
            Call(0x95dd70,{P(owner),P(second)},{P(&a)});
            if (!(i&1)) a.Write(links,&map);
            U* link=targets+d.Pick(0);
            if (i%3==0) Call(0x95c860,{P(owner),*link},{P(&a)});
            else if (i%3==1) Call(0x95b970,{P(link),P(owner)},{P(&a)});
            else Call(0x95bf70,{P(link),P(owner),0,0,0,P(&a)});
            if (i&1) {
                Call(0x95d990,w,{first->lists[1].Addr(),P(owner)});
                Call(0x95dda0,w,{P(r),P(owner)});
            } else {
                Call(0x95de60,{},{P(&a),first->lists[1].Addr(),P(owner)});
                Call(0x95ded0,{},{P(&a),P(r),P(owner)});
            }
            Call(0x95b8a0,{P(r),0,0,0,0,P(&a)});
        }
        Call(0x956f30,{P(&map)});
        Destroy(first);
        Destroy(second);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        Budget* first=Create(),*second=nullptr;
        first->Fill({i+4});
        U owner[2]{},r[5]{},copy[5]{},alias=0;
        Tree map{},v{};
        Call(0x956e90,{0,0,0,0,P(&map)});
        Call(0x956cb0,{0,0,0,0,P(&v)});
        map.Budget(1)=P(first);
        v.Insert(9,Bits(-99.f));
        {
            Reader a(f);
            cmdlist32::Bind(a,true,P(first),budget);
            if (i%3==0) a.Read(budget,first);
            else Call(i%3==1?0x95b820:0x95c8b0,{P(&a),P(first)});
            if (i&1) a.Read(links,&map);
            Call(0x95dcc0,{P(owner),0,0,0,0,P(&a)},{P(&second)});
            if (!(i&1)) a.Read(links,&map);
            Call(i%3==0?0x95c800:i%3==1?0x95b960:0x95bf60,{P(owner),P(&a),0,0,P(&a),P(&alias)});
            if (i&1) {
                Call(0x95d950,{P(&a)},{P(&v),P(owner)});
                Call(0x95dd30,{P(&a)},{P(r),P(owner)});
            } else {
                Call(0x95de30,{0,0,0,0,P(&a)},{P(&v),P(owner)});
                Call(0x95dea0,{0,0,0,0,P(&a)},{P(r),P(owner)});
            }
            Call(0x95d000,{P(&a),P(copy)});
        }
        Require(second && second!=first);
        first->Check(d);
        second->Check({i+27});
        U targets[]{0,P(first),P(second)};
        Require(alias==targets[d.Pick(0)] && map.count==d.Links());
        for (U j=0;j<map.count;++j) Require(map.Budget(j)==targets[d.Pick(j)]);
        bptest::Lexical(links,P(&map));
        v.Check(d,1);
        for (auto* row:{r,copy}) {
            Require(row[0]==d.Reservation());
            for (U j=1;j<=4;++j) Require(row[j]==Bits(d.Value(41+j)));
        }
        Call(0x956f30,{P(&map)});
        Call(0x956d50,{P(&v)});
        Destroy(first);
        Destroy(second);
    }
};
} // namespace strategybudget
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simarmy::Cases<strategybudget::Original>(argc>1 ? std::atoi(argv[1]):512,"strategybudget32.tmp");
}
