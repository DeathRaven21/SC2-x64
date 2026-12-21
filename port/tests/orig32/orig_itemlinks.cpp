#include "strategy_item_links.h"
#include "pointer_slot.h"
#include "../itemlinks_fixture.h"

namespace itemlinks {
using namespace strategy32;
using namespace strategy32::items;

struct Original {
    Item bound[3];
    U owned=0;
    List<U> slots;
    ~Original() { if (owned) Delete(item,owned); }
    static void Register() {
        condition32::RegisterTasks();
        Call(0x1084de0);
        items::Register();
        RegisterLinks();
        Original d;
        bptest::Describe(0x156673c,4);
        bptest::TestPointerSlot(ptr,item,d.bound,0x950e80,0x950e90,0x951c10);
        bptest::Describe(0x1566760,16);
        bptest::ReleaseType(ptr);
        bptest::ReleaseType(links);
    }
    static void Finish() {
        FinishLinks();
        items::Finish();
        Call(0x10b7e60);
        Call(0x10b7f20);
        condition32::FinishTasks();
    }
    void ListData(Sample d,bool fill) {
        if (fill) {
            slots.Resize(links,8);
            slots.Resize(links,3);
            for (U j=0;j<3;++j) slots.At(links,ptr,j)=bound[j].Addr();
            U spare=0;
            Call(0x9502f0,{2},{slots.Addr(),slots.words[1],P(&spare)});
            slots.Resize(links,7);
            Require(!slots.At(links,ptr,1) && !slots.At(links,ptr,6));
            for (U j=0;j<3;++j) Require(slots.At(links,ptr,j+2)==bound[j].Addr());
            slots.Resize(links,d.Length());
        }
        slots.CheckSize(links,d.Length());
        for (U j=0;j<d.Length();++j) {
            auto n=d.Pick(j);
            U target=n==4?owned:(n?bound[n-1].Addr():0);
            U& slot=slots.At(links,ptr,j);
            if (fill) slot=target;
            Require(slot==target);
        }
    }
    template<class A> void Transfer(A& a,Sample d,bool read) {
        for (auto& x:bound) cmdlist32::Bind(a,read,x.Addr(),item);
        U owner[2]{};
        auto list=[&] {
            if (read) Call(0xb66560,{links,0,0,0,P(&a)},{slots.Addr(),0});
            else Call(0xb66df0,{P(&a),0,0,0,links},{slots.Addr(),0});
        };
        if (d.ListFirst()) list();
        if (read) Call(0x9528e0,{P(owner),0,0,0,0,P(&a)},{P(&owned)});
        else Call(0x952950,{P(owner),owned},{P(&a)});
        if (!d.ListFirst()) list();
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        owned=New(item);
        squad32::Text(owned+8,d.Data().Name());
        squad32::Text(owned+0x24,d.Data().Base());
        Word(owned+0x40)=U(d.Data().Priority());
        for (U n:{4,0x44,0x48,0x5c,0x60}) Word(owned+n)=0;
        ListData(d,true);
        bptest::Lexical(links,slots.Addr());
        Writer a(f);
        Transfer(a,d,false);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        Delete(item,owned);
        owned=0;
        slots.Resize(links,4);
        for (U j=0;j<4;++j) slots.At(links,ptr,j)=bound[0].Addr();
        {
            Reader a(f);
            Transfer(a,d,true);
        }
        Require(owned && Word(owned+0x40)==U(d.Data().Priority()));
        Require(Text(owned+8)==d.Data().Name() && Text(owned+0x24)==d.Data().Base());
        ListData(d,false);
    }
};
} // namespace itemlinks
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<itemlinks::Original>(argc>1?std::atoi(argv[1]):512,"itemlinks32.tmp");
}
