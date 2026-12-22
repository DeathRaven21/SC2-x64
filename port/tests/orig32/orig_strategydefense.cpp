#include "strategy_defense.h"
#include "pointer_slot.h"

namespace strategydefense {
using namespace strategy32;
struct Original {
    static void Register() {
        Redirect();
        for (U f:{0xb5d550,0xb5e520,0xb5e800,0xb5ea60,0x1066fe0,0x1067000}) Call(f);
        RegisterDefenses();
        bptest::Describe(0x1564320,12);
        bptest::Describe(0x1564370,16);
        bptest::Describe(0x1567454,48);
        bptest::Describe(0x15674d0,4);
        bptest::Describe(0x1567500,16);
        Require(Call(0x95e380)==defense && Call(0x922940)==query && Call(0x926d00)==queries);
        for (U type:{query,queries,defense,ptr,links}) bptest::ReleaseType(type);
        for (U f:{0x95e5f0,0x95ecf0}) {
            U scratch[27]{};
            Call(0xb5cb00,{0,P(scratch)});
            scratch[0]=Word(f==0x95e5f0?query:defense);
            Call(f,{0,0,0,0,P(scratch)});
            Require(scratch[0]==0x131f4a4);
        }
        SlotData slot{};
        for (U p:{0u,P(&slot)}) {
            U ref[2]{};
            Require(Call(0x924cc0,{p,0,0,0,P(ref)})==P(ref));
            Require(ref[0]==p && ref[1]==query);
        }
        Require(Word(0x922dd8)==0xffffffffu/12);
        Defense records[3]{};
        for (auto& p:records) Call(0x95e750,{},{P(&p)});
        bptest::TestPointerSlot(ptr,defense,records,0x96bec0,0x96bed0,0x96ecc0);
        for (auto& p:records) Call(0x96cd10,{P(&p)});
    }
    static void Finish() {
        FinishDefenses();
        for (U f:{0x10b8d20,0x10b8db0,0x10b6ab0}) Call(f);
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        auto* first=Create(i&1);
        auto* second=Create();
        first->Fill(d);
        second->Fill({i+17});
        U p[]{0,P(first),P(second)},owner[2]{},ref[]{p[1],defense},owned[]{p[2],defense};
        List<U> list;
        list.Resize(links,d.Links()+4);
        list.Resize(links,d.Links());
        for (U j=0;j<d.Links();++j) list.At(links,ptr,j)=p[d.Pick(j)];
        {
            Writer a(f);
            Regs writer{};
            writer.edi=P(&a);
            Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
            if (i%3==0) a.Write(defense,first);
            else if (i%3==1) Call(0x96da70,{P(first),0,0,0,0,P(&a)});
            else Call(0x96f100,writer,{P(first)});
            if (i&2) a.Write(links,&list);
            Call(0xb66e90,writer,{P(owned),2,P(owner)});
            if (!(i&2)) a.Write(links,&list);
            U link=p[d.Pick(4)];
            if (i&1) Call(0x96edb0,{P(owner),link},{P(&a)});
            else Call(0x96d0f0,{P(&link),P(owner),0,0,0,P(&a)});
            auto extra=d.Slot<SlotData>(51);
            if (i%3==0) Call(0x924d80,writer,{P(&extra),P(owner)});
            else if (i%3==1) Call(0x925440,{},{P(&a),P(&extra),P(owner)});
            else Call(0x96c0c0,{0,0,0,0,P(&a),P(&extra)});
            if (i&1) Call(0x926a80,writer,{first->slots.Addr(),P(owner)});
            else Call(0x926c60,{},{P(&a),first->slots.Addr(),P(owner)});
        }
        Delete(first);
        Delete(second);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        auto* first=Create();
        first->Fill({i+2});
        List<U> list;
        list.Resize(links,6);
        Defense* second=nullptr;
        U ref[]{P(first),defense},owner[2]{},link=0;
        {
            Reader a(f);
            Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
            if (i%3==0) a.Read(defense,first);
            else Call(i%3==1?0x96da60:0x96f040,{P(&a),P(first)});
            if (i&2) a.Read(links,&list);
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            Require(Word(info) && Word(info+4)==defense);
            Word(info+16)=2;
            second=reinterpret_cast<Defense*>(Word(info));
            if (!(i&2)) a.Read(links,&list);
            if (i%3==2) Require(Call(0x96c610,{P(owner),P(&a),0,0,0,P(&link)})==P(&a));
            else Call(i&1?0x96ed50:0x96d0e0,{P(owner),0,0,0,P(&a),P(&link)});
            SlotData extra{};
            if (i%3==0) Call(0x924d30,{P(&a)},{P(&extra),P(owner)});
            else if (i%3==1) Call(0x925410,{0,0,0,0,P(&a)},{P(&extra),P(owner)});
            else Call(0x96c090,{P(&extra),0,0,0,P(&a)});
            d.CheckSlot(extra,51);
            List<SlotData> copy;
            if (i&1) Call(0x926930,{P(&a)},{copy.Addr(),P(owner)});
            else Call(0x926c30,{0,0,0,0,P(&a)},{copy.Addr(),P(owner)});
            copy.CheckSize(queries,d.Count());
            for (U j=0;j<d.Count();++j) d.CheckSlot(copy.At(queries,query,j),j);
        }
        first->Check(d);
        second->Check({i+17});
        U p[]{0,P(first),P(second)};
        for (auto item:p) {
            U out[2]{};
            Require(Call(0x96c120,{item,0,0,0,P(out)})==P(out));
            Require(out[0]==item && out[1]==defense);
        }
        Require(link==p[d.Pick(4)]);
        list.CheckSize(links,d.Links());
        for (U j=0;j<d.Links();++j) Require(list.At(links,ptr,j)==p[d.Pick(j)]);
        bptest::Lexical(links,list.Addr());
        Delete(first);
        Delete(second);
    }
};
} // namespace strategydefense
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simarmy::Cases<strategydefense::Original>(argc>1 ? std::atoi(argv[1]):512,"strategydefense32.tmp");
}
