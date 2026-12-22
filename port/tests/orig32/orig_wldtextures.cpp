#include "bvser.h"
#include "diskwatch_probe.h"
#include "../wldtextures_fixture.h"

namespace wldtextures {
using bvser32::Word;
struct Item { U data[5]{},state[12]{},when=0; };
static Item items[128];
static U pool,device;
static U __cdecl GetDevice() { return P(&device); }
static U __thiscall GetPool(void*) { return P(&pool); }
static U* __thiscall Texture(void*,U* out,const char* name) {
    auto& item=items[requests];
    item={};
    item.when=Request(name);
    item.data[0]=P(item.state);
    item.state[8]=1;
    out[0]=item.when?P(item.data):0;
    out[1]=0;
    return out;
}
static void __stdcall Wait(U ms) {
    Require(Word(0x18f0650)==Word(0x18f0654));
    Advance(ms);
    for (U j=0;j<requests;++j)
        if (items[j].when<=clockTick) items[j].state[11]=1;
}
struct Original {
    U storage[0x120/4]{},self=P(storage);
    Original() {
        Require(Call(0xa84d90,{},{self})==self);
        Word(0x18f0648)=self;
    }
    ~Original() {
        Word(0x18f0648)=0;
        Call(0xa84ed0,{},{self});
        Require(watch32::Empty());
    }
    void Load(const std::vector<std::string>& names,bool viaCallback) {
        std::vector<U> strings(names.size()*7);
        U begin=P(strings.data());
        for (U i=0;i<names.size();++i) {
            U p=begin+28*i;
            Word(p+24)=15;
            Call(0x405770,{0,p},{P(names[i].data()),U(names[i].size())});
        }
        Word(0x18f0650)=begin;
        Word(0x18f0654)=Word(0x18f0658)=begin+28*U(names.size());
        U control=0;
        if (viaCallback) {
            U callback[8]{},copy[8]{},moved[8]{},type[2]{};
            Require(Call(0xa805e0,{0,0,0,0,P(callback)},{0xa7f5a0})==P(callback));
            Require(callback[0]==0x15702f8 && callback[2]==0xa7f5a0);
            U manager=Word(callback[0]),invoke=Word(callback[0]+4);
            Require(manager==0xa807a0 && invoke==0xa807d0);
            Call(manager,{},{P(callback+2),P(type),4});
            Require(type[0]==0x15703b8 && !type[1]);
            Call(manager,{},{P(callback+2),P(copy+2),0});
            Call(manager,{},{P(copy+2),P(moved+2),1});
            Require(!copy[2] && moved[2]==callback[2]);
            Require(Call(invoke,{},{P(moved+2),P(&control)})&255);
            Call(manager,{},{P(moved+2),P(moved+2),2});
            Require(!moved[2]);
        } else Require(Call(0xa7f5a0,{},{P(&control)})&255);
        Require(Word(0x18f0650)==begin && Word(0x18f0654)==begin);
        Word(0x18f0650)=Word(0x18f0654)=Word(0x18f0658)=0;
        auto first=Word(self+0x64),last=Word(self+0x68);
        Require((last-first)/8==requests && Word(self+0x6c)-first>=names.size()*8);
        for (U i=0;i<requests;++i) {
            auto p=first+i*8;
            Require(!Word(p+4) && Word(p)==(items[i].when?P(items[i].data):0));
        }
    }
};
static void Prepare() {
    bvser32::Redirect();
    watch32::Install();
    static U ops[15]{},methods[14]{};
    device=P(ops); pool=P(methods);
    ops[14]=U(GetPool);
    methods[13]=U(Texture);
    HookJump(0x4332a0,reinterpret_cast<void*>(GetDevice));
    SetImport(0x10c54b0,reinterpret_cast<void*>(Wait));
}
} // namespace wldtextures

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    wldtextures::Prepare();
    return wldtextures::Run<wldtextures::Original>(argc,argv);
}
