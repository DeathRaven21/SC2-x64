#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../unitbuff_fixture.h"

namespace unitbuff {
using namespace aibrain32;
struct Original {
    script32::State vm;
    unit32::Unit actor,product;
    U plain[0x2e0/4]{};
    U vt[28]{},builder[0x70/4]{P(vt)};
    U atkVt[43]{},attacker[0xb0/4]{P(atkVt)};
    rules32::Rules rules{0x3c};
    U objects[4][0x1c0/4]{};
    U arms[2]{P(objects[0]),P(objects[1])},weapons[2]{P(objects[2]),P(objects[3])};
    U bp[0x8f0/4]{},data[3][0x3d0/4]{},resolved[3]{};
    static void __thiscall AutoRepair(void*,U active) { std::printf("repair%u ",active&255); }
    static void __thiscall Arms(void*,U active) { std::printf("arms%u ",active&255); }
    Original() {
        vt[0x6c/4]=P(reinterpret_cast<void*>(AutoRepair));
        vt[0x64/4]=P(reinterpret_cast<void*>(Arms));
        vt[0x68/4]=0x659ee0;
        vt[0x34/4]=0x657db0;
        builder[0x4c/4]=P(arms);
        builder[0x50/4]=P(arms+2);
        atkVt[0x18/4]=0x692fa0;
        atkVt[0x1c/4]=0x694a80;
        atkVt[0x20/4]=0x694ab0;
        atkVt[0x28/4]=0x692f80;
        atkVt[0x98/4]=0x692fd0;
        atkVt[0xa8/4]=0x693000;
        attacker[0x90/4]=P(weapons);
        attacker[0x94/4]=P(weapons+2);
        Word(actor.Obj()+0x19c)=P(bp);
        Word(actor.Obj()+0x690)=P(bp);
        const char* labels[]{"Turret","1","Dummy"};
        for (U j=0;j<3;++j) {
            resolved[j]=P(data[j]);
            data[j][0x5c/4]=j+1;
            auto* label=&data[j][0x2e8/4];
            std::strcpy(reinterpret_cast<char*>(label+1),labels[j]);
            label[5]=U(std::strlen(labels[j]));
            label[6]=15;
        }
        bp[0x8e4/4]=P(resolved);
        bp[0x8ec/4]=P(resolved+3);
        Describe();
        Apply(vm);
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(table)});
        blueprint32::Set(vm.Get(),table,"unit_methods");
        blueprint32::Release(table);
        blueprint32::Run(vm,init);
        Call(0x4fb060,{},{P(attacker)+0xc});
        scripttask32::Attach(vm,P(attacker)+0xc,"attackManager");
        const char* names[]{"arm0","arm1","w0","w1"};
        for (U j=0;j<4;++j) {
            // Both controllers place the CScriptObject base at +0x10.
            Call(0x4fb060,{},{P(objects[j])+0x10});
            scripttask32::Attach(vm,P(objects[j])+0x10,names[j]);
        }
        PutCategory(vm,rules,"catA",{1,77});
        PutCategory(vm,rules,"catB",{139});
        for (U i=0;i<2;++i) {
            Word(weapons[i]+0x48)=resolved[i];
            Call(0x7e5f70,{weapons[i]+0x160});
        }
        Word(weapons[0]+0xa4)=resolved[0];
        Word(weapons[1]+0xa4)=resolved[1];
        for (U e:{actor.Entity(),product.Entity(),P(plain)}) {
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,e!=P(plain));
            scripttask32::Attach(vm,e,e==actor.Entity()?"actor":e==product.Entity()?"product":"plain");
        }
    }
    ~Original() {
        for (U w:weapons) Call(0x7e5f80,{0,0,0,0,w+0x160});
        Call(0x4fb400,{},{P(attacker)+0xc});
        for (auto& o:objects) Call(0x4fb400,{},{P(o)+0x10});
        for (U e:{actor.Entity(),product.Entity(),P(plain)}) Call(0x4fb400,{},{e});
    }
    void Run(U i,U dead,U gone,U lo,U hi) {
        U targets[]{0,P(plain)+4,actor.Entity()+4,product.Entity()+4};
        Word(actor.Obj()+0x78c)=targets[(i/8)%4];
        Word(actor.Obj()+0x85c)=i%5 ? P(&builder):0;
        attacker[0x6c/4]=targets[(i/3)%4];
        attacker[0xac/4]=i%2;
        Word(actor.Obj()+0x848)=(i/4)%3 ? P(attacker):0;
        bp[0x8e8/4]=P(resolved+(i/39)%4);
        Word(actor.Obj()+0x18c)=dead<<8;
        plain[0x184/4]=gone<<8;
        Word(actor.Obj()+0x318)=lo;
        Word(actor.Obj()+0x31c)=hi;
        U command[0x144/4]{};
        U queue[]{i%4==1 ? 0:P(command)+4,0,P(command)+4,0};
        command[0x124/4]=i%4==3 ? 1:2;
        command[0x128/4]=P(plain)+4;
        command[0x13c/4]=U(-1);
        float dest[]{float(i)*.125f,3.25f,150.f-float(i)*.25f};
        float target[]{-1.25f,float(i)*.5f,3.5f};
        std::memcpy(&command[0x130/4],dest,sizeof(dest));
        std::memcpy(&plain[0xa8/4],target,sizeof(target));
        std::memcpy(&plain[0x1bc/4],target,sizeof(target));
        builder[0x64/4]=P(queue);
        builder[0x68/4]=P(queue)+(i%4 ? sizeof(queue):0);
        Word(actor.Obj()+0x90)=lo;
        float rate=25.f-float(i)*0.125f;
        std::memcpy(&bp[0x410/4],&rate,sizeof(rate));
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        U e=actor.Obj();
        for (U a:{e+0x318,e+0x31c,e+0x90,e+0x9c,P(plain)+0x94,e+0x720,e+0x728,e+0x328,e+0x32c})
            std::printf("%08x ",Word(a));
        std::printf("%x ",attacker[0xac/4]);
        for (U w:weapons) {
            U begin=Word(w+0x164),end=Word(w+0x168);
            std::printf("%x ",(end-begin)/40);
            for (U p=begin;p<end;p+=40) {
                auto& cat=*reinterpret_cast<category32::Category*>(p);
                std::printf("%x:",cat.first);
                for (U* q=cat.begin;q!=cat.end;++q) std::printf("%x,",*q);
            }
        }
        std::puts(Result(vm).c_str());
    }
};
} // namespace unitbuff

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    Call(0x5046e0);
    Call(0x1066630);
    Call(0x10783e0);
    Call(0x1070280);
    Call(0x107b0e0);
    Call(0x107b0f0);
    Call(0x107b100);
    Call(0x107b150);
    Call(0x107b160);
    Call(0x107b170);
    Call(0x107b180);
    Call(0x107b190);
    for (unsigned f:{0x107b1a0,0x107b1b0,0x107b1c0,0x107b230,0x107b240}) Call(f);
    Call(0x107b210);
    for (unsigned start:{0x107b450,0x107b460,0x107b640,0x107b650,0x107bc40,0x107bc90,0x107bca0,0x107bcb0,0x107bcc0})
        Call(start);
    Call(0x1078490);
    Call(0x10786a0);
    return unitbuff::Cases<unitbuff::Original>(argc,argv);
}