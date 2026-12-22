#include "world_snapshot.h"
#include "spatialtree.h"
#include "../unitlife_fixture.h"

namespace worldselect {
struct LifeTest : Input {
    using Input::Input;
    U other[0x1c0/4]{0x139f18c};
    U army[0x300/4]{},callbacks[1]{P(reinterpret_cast<void*>(&Removed))};
    U listener[3]{P(callbacks),0,0};
    static bool __cdecl Changing(U end) { Show(0xe00+(end&1));return false; }
    static void __thiscall Removed(U,U u) {
        VerifyInput(Word(u+0x680) && Word(u+0x1e8));
        Show(Word(u+0x1a8));Show(Word(u+0x694));Show(Word(u+0x29c));
    }
    void Roster() {
        U v[4]{};
        Call(0xaa3360,{P(army),0,0,0,P(v)});
        Show((v[2]-v[1])/8);
        for (U p=v[1];p<v[2];p+=8) Show(Word(p)?Word(Word(p)+0x1a0):0);
        Call(0xaa3c40,{0,0,0,0,P(v)});
        for (U offset:{0x278,0x284,0x290}) Show(army[(offset+8)/4]);
    }
    void Run(Life f) {
        auto* spatial=view.data+0x68/4;
        Call(0x532a30,{},{P(spatial)});
        Call(0x532bf0,{0,128,0,0,P(spatial)},{128});
        for (U p=spatial[1];p!=spatial[2];p+=4)
            if (Word(p)) tree::Original::InitMasks(tree::Ptr(Word(p)));
        view.armies[0]=P(army);
        view.data[0x40c/4]=P(view.armies+1);
        for (U offset:{0x278,0x284,0x290}) Call(0x9ca190,{0,P(army)+offset});
        Word(0x18ca648)=P(reinterpret_cast<void*>(Changing));
        Byte(0x15268bb)=0;
        U channel=view.Address()+0x20;
        Word(channel)=Word(channel+4)=P(listener+1);
        listener[1]=listener[2]=channel;
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        U release=(f.i>>4)&1;
        U old=release ? Call(0xefe00e,{},{0x6c0}) : units[0].Address();
        std::memset(reinterpret_cast<void*>(old),0,0x6c0);
        for (U j=0;j<3;++j) {
            U u=j ? units[j].Address() : old;
            U constant[12]{12+j,Call(0x5b6f60,{0,view.data[0x30/4]},{f.Category(j)}),0,1};
            constant[4]=f.Flag(j,0);
            constant[7]=f.Flag(j,1);
            constant[11]=f.Flag(j,2);
            for (U k=0;k<3;++k) constant[8+k]=floats::Bits(f.Value(j,k));
            VerifyInput(Call(0xab56d0,{0,view.Address()},{u,P(constant)})==u);
            for (U off:{0x1fc,0x208,0x218}) Show(Byte(u+off));
            for (U k=0;k<3;++k) floats::Print(Word(u+0x20c+4*k));
            for (U off:{0x21d,0x21e,0x21f}) Show(Byte(u+off));
            for (U off:{0x680,0x684,0x688}) Show(Word(u+off)!=0);
            Show(Word(u+0x694));
            blueprint32::Set(ui.Get(),reinterpret_cast<U*>(u+0x1e8),f.Name(j));
            if (f.Selected(j)) {
                U out[3]{};
                Call(0x9c5d70,{0,0,0,0,P(out)},{Selection(),u});
            }
            Call(0xab7120,{0,u},{10});
        }
        Roster();
        VerifyInput(!ui.Run(initLife));
        if (f.i&4) VerifyInput(!ui.Run("mutate=true"));
        Word(old+0x29c)=f.Next();
        other[0x1a8/4]=15;
        for (U j=0;j<3;++j) {
            map.nodes[j].key=13+j;
            map.nodes[j].value=j==2 ? P(other) : units[j+1].Address();
        }
        Call(0xa8f770,{0,0,0,0,channel},{old});
        if (f.i&8) VerifyInput(Call(0xabe8c0,{0,old+0x1c8},{release})==old);
        else VerifyInput(Call(0xab5d80,{0,old},{release})==old);
        // The receiving frame refreshes the surviving selection after all
        // hidden objects have been destroyed and the unit tickers have run.
        Call(0xa89da0,{},{view.Address()});                                    // 0xa8b690
        Roster();
        for (U id:{12,13,14}) Show(view.Selected(id));
        Show(view.data[0x4f0/4]);
        U live=0,head=Word(Selection()+4);
        for (U p=Word(head);p!=head;Call(0x74dd60,{0,0,P(&p)})) live+=Word(p+16)!=0;
        Show(live);
        VerifyInput(!ui.Run(finalLife));
        std::printf("%s",blueprint32::Result(ui).c_str());
        for (U j:{1,2}) Call(0xab5da0,{},{units[j].Address()});
        Call(0xaa3c40,{0,0,0,0,P(army)+0x268});
        for (U offset:{0x278,0x284,0x290}) Call(0x9ca100,{0,P(army)+offset});
        Call(0x532ae0,{},{P(spatial)});
        Word(0x18ca648)=0;
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::advanceUnits,[](auto rules,unsigned n) {
        worldselect::RegisterUnitForms();
        worldselect::Lifetimes<worldselect::LifeTest>(rules,n);
    });
}
