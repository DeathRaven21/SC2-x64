#include "blueprint.h"
#include "statvalues.h"
#include "driver_orders.h"
#include "user_command.h"
#include "spatial_entities.h"
#include "../uisession_fixture.h"

namespace uisession {
using bvser32::Word;
struct Original {
    script32::State vm;
    clients::Host local{1,1,false};
    U table[1]{P(reinterpret_cast<void*>(Receive))};
    U sink[3]{P(table),P(sink+1),P(sink+1)};
    U send[2]{};
    local32::Driver driver{P(send),0};
    usercmd32::Database db{0};
    U view[0x540/4]{},slots[6]{},army[6][0x1e4/4]{},words[6][3]{};
    static void __thiscall Receive(U,U message,U) { clients::Message(message); }
    static void Text(U* at,const char* str) {
        auto& t=*reinterpret_cast<stats32::Text*>(at);
        t.size=std::strlen(str);
        if (t.size<16) {
            std::memcpy(t.small,str,t.size+1);
            t.capacity=15;
        } else {
            t.heap=const_cast<char*>(str);
            t.capacity=t.size;
        }
    }
    Original() {
        Word(0x18ca63c)=P(view);
        Word(0x18f0698)=driver.Address();
        view[0x414/4]=db.Address();
        Call(0x5ddf70,{0,local.m},{P("local"),0,42,0});
        Call(0x7f0970,{P(send),local.m});
        Call(0x4a4330,{local.m+4},{0,31,P(sink)});
        driver.memory[2]=local.m;
        for (U id:ids) {
            U data[15]{id,0,0x3f800000};
            data[14]=15;
            U cmd=db.Create(P(data),false,0);
            Check(cmd==db.Find(id));
            Word(cmd+0x9c)=37;
        }
        U info=Word(Word(0xa471b6)+1);
        Check(Word(info+12)==1 && Word(Word(Word(info+16)+16)+12)==0xa47227);
        for (U f:{0x1066560,0x108b3a0,0x108b3b0,0x108b3c0,0x108b3d0}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
    }
    ~Original() {
        Call(0x4a44c0,{},{P(sink)});
        Word(0x18ca63c)=Word(0x18f0698)=0;
    }
    void Fill(U k,Trial t) {
        U* a=army[k];
        slots[k]=t.Live(k)?P(a):0;
        Text(a+1,t.Name(k));
        Text(a+8,t.Name(k+1));
        a[0x3c/4]=t.Mix(k)&1;
        a[0x160/4]=t.Mix(k+1);
        a[0x168/4]=t.Mix(k+2);
        Text(a+0x16c/4,t.Personality(k));
        a[0x188/4]=t.Mix(k)%6-1;
        a[0x18c/4]=((t.Mix(k)>>2)&1)<<24;
        a[0x1e0/4]=(t.Mix(k)>>3)&1;
        a[0x140/4]=t.i%3;
        a[0x148/4]=P(words[k]);
        a[0x14c/4]=P(words[k]+(t.i+k)%4);
        for (U n=0;n<3;++n) words[k][n]=t.Mask(k,n);
    }
    void CheckCopy(U count) {
        U copy[4]{};
        Check(Call(0xa471b0,{},{P(copy),P(view+0x404/4)})==P(copy));
        Check(copy[2]==copy[1]+count*4 && copy[3]==copy[2] && copy[1]!=P(slots));
        for (U k=0;k<count;++k) Check(Word(Call(0xa47270,{P(copy),0,k}))==slots[k]);
        Call(0xa47240,{0,0,0,0,P(copy)});
        Check(!copy[1] && !copy[2] && !copy[3]);
    }
    void Counts() {
        for (U id:ids) std::printf(" %d",int(Call(0xaa69c0,{0,0,db.Find(id)})));
    }
    std::string Run(Trial t) {
        view[0x4c0/4]=t.Focus();
        view[0x408/4]=P(slots);
        view[0x40c/4]=P(slots+t.Slots());
        for (U k=0;k<t.Slots();++k) Fill(k,t);
        CheckCopy(t.Slots());
        Word(local.m+0x49c)=t.Speed();
        Word(local.C(0)+0xe0)=t.Limit();
        driver.Set(t.i,0,1);
        Check(Call(0xa429f0,{},{P(vm.wrapper)})==1 && vm.Top()==1);
        float rate=float(t.Speed()<t.Limit()?t.Speed():t.Limit());
        Check(!std::memcmp(&rate,reinterpret_cast<void*>(Word(vm.Get()+0x20)-4),4));
        Call(0x426690,{},{vm.Get(),1});
        blueprint32::Run(vm,t.Script());
        Counts();
        Call(0x7f2190,{0,P(send)},{1});
        Call(0x5df390,{0,local.m},{t.i+1});
        db.Advance(t.i+1);
        Counts();
        return blueprint32::Result(vm);
    }
};
} // namespace uisession
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    spatial32::Prepare();
    clients::Init();
    HookJump(0xf05a6b,reinterpret_cast<void*>(_stricmp));
    return uisession::Cases<uisession::Original>(argc,argv);
}