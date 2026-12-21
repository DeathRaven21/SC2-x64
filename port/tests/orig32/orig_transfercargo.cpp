#include "unit_transfer.h"
#include "spatial_entities.h"
#include "../transfercargo_fixture.h"

namespace transfer {
struct CargoRules {
    U methods[51]{},vt=P(methods),empty[10]{};
    static U __thiscall Lookup(U* self,const char*) { return P(self+1); }
    CargoRules() { methods[50]=P(reinterpret_cast<void*>(Lookup)); }
};
struct Convoy : Driver {
    CargoRules empty;
    unit32::Unit cargo[6];
    U children[2][4]{},threads[6][8]{},motors[6][0x1f0/4]{},launch[5]{~0u};
    U before=0,after=0,entityDB[12]{},head=P(entityDB)+24;
    U bone[34]{P("Root")},skel[12]{0,0,0,P(bone),P(bone+34)},pose[16]{0,0,P(skel)},model[4]{P(pose)};
    inline static Convoy* current=nullptr;
    static U __stdcall Construct(U memory,spawn32::Creation* d) {
        auto& x=*current;
        Check(memory && d->army==x.dest && !d->builder);
        Call(0xefe003,{},{memory});
        if (d->bp==P(x.bp[0])) { Show(0xa03);return x.t; }
        for (U j=0;j<3;++j)
            if (d->bp==P(x.bp[2+j])) { Show(0xa00+j);return x.cargo[j+3].Obj(); }
        std::abort();
    }
    explicit Convoy(const CargoTrial& q) : Driver(q) {
        current=this;
        HookJump(0x7958b0,reinterpret_cast<void*>(Construct));
        Check(!vm.Run(cargoScript));
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&empty.vt);Word(s+0x8dc)=P(vm.wrapper);
        Word(s+0x9cc)=P(entityDB);Word(head)=Word(head+4)=head;
        Byte(b+0x1a9)=Byte(b+0x18d)=0;
        Word(P(bp[0])+0x650)=Bits(q.Denied(3)?5:1);
        Byte(dest+0x30c)=0;Word(dest+0x308)=Bits(4);
        Word(b+0x1e8)=Word(b+0x1ec)=P(children[0]);Word(b+0x1f0)=P(children[0]+4);
        Word(t+0x1e8)=Word(t+0x1ec)=P(children[1]);Word(t+0x1f0)=P(children[1]+4);
        Word(b+0x864)=before=Call(0x6a7240,{},{b});
        Word(t+0x864)=after=Call(0x6a7240,{},{t});
        Word(t+0x82c)=P(model);
        Word(before+0x148)=P(launch);Word(before+0x14c)=Word(before+0x150)=P(launch+5);
        for (U k=0;k<6;++k) {
            U j=k%3,u=cargo[k].Obj(),type=P(bp[2+j]);
            Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
            scripttask32::Attach(vm,u+8,tags[k]);
            Word(type+0xdc)=0x10101;Word(type+0x7f8)=j+1;Word(type+0x650)=Bits(q.Denied(j)?5:1);
            Word(type+0x520)=Bits(float(j+1));Word(type+0x524)=Bits(float(j+2));
            Word(u+0x82c)=P(model);Word(u+0x1ac)=s;Word(u+0x198)=q.Id(j)+(k>=3?20:0);
            Word(u+0x1b0)=k>=3?dest:P(&army);Word(u+0x19c)=type;
            Word(u+0xa0)=Bits(1);Word(u+0xb0)=Bits(float(j+1));Word(u+0xb4)=Bits(2);Word(u+0xb8)=Bits(3);
            Word(u+0x48)=P(threads[k]);Word(u+0x154)=1;Word(u+0x1fc)=Word(u+0x200)=~0u;
            Byte(u+0x18d)=k<3 && q.Killed(j);Byte(u+0x1a9)=k<3 && q.DestroyedCargo(j);
            String(u+0x370,tags[k]);
            if (q.Mobile(j)) {
                motors[k][0]=u;motors[k][0x7c/4]=motors[k][0x80/4]=1;
                Word(u+0x758)=P(motors[k]);
            }
            if (k>=3) continue;
            if (q.Stored(j)) Call(0x6a5fc0,{0,before},{u});
            else {
                Call(0x630860,{u+0x77c,0,0,0,b});
                U attachment[]{b+12,0,U(q.Parent(j)),U(q.Child(j)),Bits(1),0,0,0,Bits(1),0,Bits(2)};
                Check(Call(0x79ea80,{0,u+8},{P(attachment)})&1);
            }
        }
    }
    ~Convoy() {
        Word(before+0x148)=Word(before+0x14c)=Word(before+0x150)=0;
        Call(0x6a6cd0,{0,after},{1});Call(0x6a6cd0,{0,before},{1});
        Check(Word(head)==head && Word(head+4)==head);
        for (auto& a:cargo) {
            Call(0x630860,{a.Obj()+0x77c});
            Call(0x4fb400,{},{a.Entity()});
        }
        Word(0x18ca52c)=0;current=nullptr;
    }
    void MoveCargo(const CargoTrial& q) {
        U u=Call(0x8795f0,{0,s},{b,dest});
        Check(u==(q.Denied(3)?0:t));
        Show(!!u);Show(Byte(b+0x1a9));
        Show(Word(proxy+0x1c));
        for (U i=0;i<Word(proxy+0x1c);++i) {
            U e=page[i/4][i%4];Show(e==b+8?99:Word(e+0x190));
        }
        for (U unit:{b,t}) Show((Word(unit+0x1ec)-Word(unit+0x1e8))/4);
        for (U p:{before,after}) {
            Show(Word(p+0x2c));Show((Word(p+0x6c)-Word(p+0x68))/4);
            for (U i=Word(p+0x68);i!=Word(p+0x6c);i+=4) Show(Word(Word(i)+0x190));
            Show((Word(p+0xb8)-Word(p+0xb4))/16);
            for (U i=Word(p+0xb4);i!=Word(p+0xb8);i+=16) Show(Word(i));
        }
        for (auto& a:cargo) {
            U c=a.Obj();
            Show(Byte(c+0x1a9));Show(Word(c+0x1f4)!=0);Show(Word(c+0x77c)!=0);
            Show(Word(c+0x1fc));Show(Word(c+0x200));Show(!!(Word(c+0x318)&(1u<<14)));
            std::printf("[%s]",reftest::Data(*reinterpret_cast<reftest::Text*>(c+0x370)));
        }
    }
};
} // namespace transfer
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    spatial32::Prepare();
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220}) Call(f);
    int result=transfer::CargoCases<transfer::Convoy>(argc,argv);
    scripttask32::Finish();
    return result;
}
