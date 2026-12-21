#include "entity_spawn.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../entityretire_fixture.h"

namespace retirement {
using namespace spawn32;
struct Original : World {
    U objects[4]{},ids[4]{};
    void Begin(U) { Check(!vm.Run(Init)); }
    void Create(U j,U i) {
        char source[]="item=make(0)";
        source[10]+=char(j);
        Check(!vm.Run(source));
        U table[5]{};
        Call(0x46f8c0,{},{vm.Get(),P("item")});
        Call(0x46f450,{0,P(table)},{P(vm.wrapper),U(-1)});
        U e=objects[j]=Call(0xefe00e,{},{0x2c8});
        std::memset(reinterpret_cast<void*>(e),0,0x2c8);
        U id=ids[j]=Allocate(0x10000000);
        Check(Call(0x75da30,{0,0,0,0,0,sim},{e,P(table),id})==e);
        Call(0x41f710,{0,P(table)});
        Print(U(vm.Top()));Call(0x426690,{},{vm.Get(),U(vm.Top())});
        U task=Word(e+0x40);
        Word(task+0x14)=i+j+2;
        if ((i>>j)&1) Call(0x4087f0,{task});
        U count=(i+j*3)%8;
        if (count) {
            U data=Call(0xefe00e,{},{count*60});
            std::memset(reinterpret_cast<void*>(data),0,count*60);
            for (U k=0;k<count;++k) Word(data+k*60+4)=1000*i+100*j+k;
            Word(e+0x27c)=data;
            Word(e+0x280)=Word(e+0x284)=data+count*60;
        }
    }
    void Join(U child,U parent,U i) {
        U record[]={objects[parent]+4,0,i+parent,child+3,Bits(1.f),0,0,0,Bits(float(i)),Bits(float(child)),Bits(-2.f)};
        Print(Call(0x75f050,{0,objects[child]},{P(record)})&1);
    }
    void Separate(U child,U parent) {
        Print(Call(0x75f1f0,{0,objects[child]},{objects[parent],0,0})&1);
    }
    void Show(U j) {
        U e=objects[j],thread=Word(e+0x40);
        Print((Word(e+0x1e4)-Word(e+0x1e0))/4);
        Print(Word(e+0x1ec)?Word(Word(e+0x1ec)-4+0x190):~0u);
        Print(Word(thread+0x14));Print(Word(thread+0x18)&255);
        for (U k=0;k<9;++k) Print(Word(e+0x1f4+4*k));
    }
    void Destroy(U j) {
        U e=objects[j];
        Call(0x760110,{0,e});
        Check((Word(e+0x1a0)&0xff0000)==0x10000 && Word(e+0x27c)==Word(e+0x280));
        Check(Find(ids[j])==e);
        Print(Word(db+0x28));
        objects[j]=0;
    }
    void Update() {
        Call(0x76ce40,{},{db});
        for (U j=0;j<4;++j) Check(Find(ids[j])==objects[j]);
    }
    void InsertLight(U id,U offset,U source) {
        U queue=sim+0xa98,first=Word(queue+4),n=(Word(queue+8)-first)/4;
        U pos=offset%(n+1),value=P(&id);
        if (source && n) value=first+4*(source%n);
        Call(0x756630,{0,queue},{first+4*pos,value});
        Check(Word(queue+8)-Word(queue+4)==4*(n+1));
    }
    void End() {
        for (U it=Word(sim+0xa9c);it!=Word(sim+0xaa0);it+=4) Print(Word(it));
        Word(sim+0xaa0)=Word(sim+0xa9c);
        Call(0x46f8c0,{},{vm.Get(),P("events")});
        std::printf("%s\n",reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        Call(0x408ec0,{0,stage});
        Check(!vm.Top() && Word(head)==head);
    }
    void Shutdown() {
        if (Word(sim+0xa9c)) Call(0xbbc8a0,{},{Word(sim+0xa9c)});
    }
};
} // namespace retirement
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    int rc=retirement::Cases<retirement::Original>(argc,argv);
    weaponvm::Finish();
    vector32::LengthError(0x756260);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
    Call(0x756260);
    Check(vector32::captured);
    return rc;
}