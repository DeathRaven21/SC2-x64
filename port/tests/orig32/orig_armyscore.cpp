#include "fresh_script.h"
#include "vector_unwind.h"
#include "../armyscore_fixture.h"

namespace armyscore {
// Enter the original caught-script-error handler with its error slot only.
// The comparison harness does not supply the retail C++ exception runtime.
struct Error {
    U* vt;
    U releases=0;
    static void __thiscall Release(Error* e) { ++e->releases; }
};
__attribute__((naked)) static U __cdecl Catch(U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tsubl $24,%esp\n\t"
                     "movl 12(%ebp),%eax\n\tmovl %eax,-24(%ebp)\n\t"
                     "call *8(%ebp)\n\tleave\n\tret");
}
template<class F> static void Walk(U node,U head,const F& visit) {
    if (node==head) return;
    Walk(Word(node),head,visit);
    visit(node+12);
    Walk(Word(node+8),head,visit);
}
static void Print(U table) {
    U head=Word(table+4);
    Walk(Word(head+4),head,[](U p) {
        U values=p+4;
        Show(Word(p));Show(Word(values+8));
        U root=Word(values+4);
        Walk(Word(root+4),root,[](U pair) {
            U name=Word(pair+24)<16?pair+4:Word(pair+4);
            Cell(reinterpret_cast<char*>(name),Word(pair+28));
        });
    });
}
static void Play(U sim,const Trial& t) {
    U vt[]{0,P(reinterpret_cast<void*>(Error::Release))};
    Error error{vt};
    Verify(Catch(0x829da6,P(&error))==0x829d71 && error.releases==1);
    U armies=Word(sim+0x938),rules=Word(sim+0x8cc);
    for (U j=0;j<t.count;++j) {
        U stats=Word(Word(armies+4*j)+0x2b4);
        int kills=t.Kills(j);
        float energy=t.Energy(j),built=t.Built(j,0)+t.Built(j,1);
        Call(0x64e0b0,{0,stats,0,0,0,P(&kills)},{P("Enemies_Killed")});
        Call(0x64e0f0,{0,stats,0,0,0,P(&energy)},{P("Economy_TotalProduced_Energy")});
        Call(0x64e0f0,{0,stats,0,0,0,P(&built)},{P("Units_History")});
        for (U i=0;i<2;++i) {
            U bp=Call(0x5b6f60,{0,rules},{i});
            Call(0x8223b0,{0,stats},{P("Units_History"),bp,Bits(t.Built(j,i))});
        }
    }
    struct Receiver {
        U prefix[0x568/4]{};
        U scores[3]{};
    } receiver;
    U* user=receiver.scores;
    Call(0x892100,{0,0,0,0,P(user)});
    for (U stage=0;stage<3;++stage) {
        Word(sim+0x920)=t.Tick(stage);
        if (stage!=1) {
            U frame[3]{};
            Call(0x892100,{0,0,0,0,P(frame)});
            for (U j=0;j<t.count;++j) {
                U stats=Word(Word(armies+4*j)+0x2b4);
                U score[3]{},copy[3]{};
                Verify(Call(0x823830,{0,0,0,0,0,stats},{P(score)})==P(score));
                Verify(Call(0x8241b0,{P(score),0,0,0,P(copy)})==P(copy));
                Call(0x518a60,{P(score)});
                U dest=Call(0x87f980,{0,P(frame)},{P(&j)});
                Call(0x826a50,{dest},{P(copy)});
                Call(0x518a60,{P(copy)});
            }
            U out=0;
            Call(0x871660,{0,0,0,0,P(user),P(&out)},{Word(user[1]),user[1]});
            Call(0xa90600,{P(user)},{P(frame)});
            Call(0x8717d0,{P(frame)});
        }
        U copy[3]{};
        if (stage==1) Call(0xa8f200,{},{P(copy),P(user)});
        else {
            Regs args{};
            args.eax=P(&receiver);
            args.esi=P(copy);
            Verify(Call(0xad4570,args)==P(copy));
        }
        Print(P(copy));
        // Use an independent table to test deep copies, changing hints,
        // repeated keys, bidirectional iteration and partial erasure.
        U head=copy[1],source=Word(head)+16;
        for (U i=0;i<20;++i) {
            U value[]={U(t.Extra(i)),Word(source),Word(source+4),Word(source+8)};
            U result[2]{};
            if (i&1)
                Call(0x8839e0,{P(copy)},{P(result),P(value)});
            else
                Call(0x881a40,{P(copy),0,0,0,P(result)},{Word(head),P(value)});
            Verify(Word(result[0]+12)==value[0]);
            if (result[0]+16!=source) Verify(Word(result[0]+20)!=Word(source+4));
            Show(Word(result[0]+12));Show(copy[2]);
        }
        U it=Word(head);
        while (it!=head) {
            Show(Word(it+12));
            Call(0x8715e0,{0,0,P(&it)});
        }
        for (U j=0;j<copy[2];++j) {
            Call(0x885010,{0,0,P(&it)});
            Show(Word(it+12));
        }
        U first=Word(head),last=Word(head+8),out=0;
        Call(0x8715e0,{0,0,P(&first)});
        Call(0x871660,{0,0,0,0,P(copy),P(&out)},{first,last});
        Verify(out==last && copy[2]==2);
        Show(Word(Word(head)+12));Show(Word(last+12));
        Call(0x8717d0,{P(copy)});
    }
    Call(0x8717d0,{P(user)});
}
} // namespace armyscore

int main(int argc,char** argv) {
    int result=freshscript::Cases<armyscore::Trial>(argc,argv,{},armyscore::Play);
    if (!result) vector32::Cleanup(0x884de0,{0x884e69});
    return result;
}
