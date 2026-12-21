#include "script_state.h"
#include "bvser.h"
#include "taskcounts.h"
#include "statvalues.h"
#include "../decal_fixture.h"

namespace decal {
using bvser32::Word;
unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
stats32::Text& Text(U p) { return *reinterpret_cast<stats32::Text*>(p); }

void Print(U p) {
    for (unsigned i=0;i<9;++i) Add(Word(p+4*i));
    Name(Text(p+0x24).c_str());Name(Text(p+0x40).c_str());
    Add(Byte(p+0x5c));Add(Word(p+0x60));Add(Word(p+0x64));
    Name(Text(p+0x68).c_str());Add(Word(p+0x84));Add(Word(p+0x88));Add(Word(p+0x8c));
}

struct Original {
    script32::State vm;
    U state[0xb70/4]{},army[4][0x274/4]{},ally[4]{},ptrs[4]{};
    U buffer[0xcec/4]{},sim=P(state),b=P(buffer);
    U reconVT[18]{},armyVT[9]{},recon[4][2]{};
    static U __thiscall Visible(U* self,int* rect,float elevation,U request) {
        return Visibility(self[1],rect[0],rect[1],rect[2],rect[3],elevation,request);
    }
    static U __thiscall HasFog(U* self) { return Fog(self[1]); }

    Original() {
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x938)=P(ptrs);Word(sim+0x93c)=P(ptrs+Armies());
        armyVT[8]=0x80b6d0;reconVT[3]=reinterpret_cast<U>(&Visible);reconVT[17]=reinterpret_cast<U>(&HasFog);
        for (U i=0;i<Armies();++i) {
            U a=ptrs[i]=P(army[i]);
            Word(a)=P(armyVT);
            Word(a+8)=Index(i);Byte(a+0x44)=Civilian(i);
            ally[i]=Allies(i);
            Word(a+0x108)=P(ally+i);Word(a+0x10c)=P(ally+i+1);
            Word(a+0x270)=P(recon[i]);
            recon[i][0]=P(reconVT);recon[i][1]=i;
        }
        Require(Call(0x8b0bb0,{},{b,sim})==b);
        U storage[0xd8/4]{},blank=P(storage),ref[2]{};
        Call(0x8b0370,{},{blank});
        Call(0x8b0350,{0,blank},{P(ref)});
        Require(ref[0]==blank && ref[1]==0x18e6668);
        Print(blank+0x3c);
        Call(0x8b05b0,{0,blank},{0});
        Require(std::string(reinterpret_cast<const char*>(Call(0x8b1a50,{0,ref[1]})))=="CDecalHandle");
        Call(0x8b43f0,{},{P(ref)});
        Require(ref[0] && ref[1]==0x18e6668);
        Call(0x8b4470,{},{ref[0]});
        Call(0x8b4490,{},{P(ref),blank});
        Require(ref[0]==blank && ref[1]==0x18e6668);
        Call(0x8b44f0,{},{ref[0]});
    }
    ~Original() { Call(0x8b0cb0,{},{b}); }

    void Create(const Input& in) {
        U info[36]{},p=P(info);
        Require(Call(0x8b7260,{0,0,0,0,p})==p);
        std::memcpy(info,in.pos.data(),12);
        std::memcpy(info+3,in.size.data(),12);
        std::memcpy(info+6,in.rotation.data(),12);
        stats32::Init(Text(p+0x24),in.texture.c_str());
        stats32::Init(Text(p+0x40),in.secondary.c_str());
        stats32::Init(Text(p+0x68),in.type.c_str());
        Byte(p+0x5c)=in.limited;Word(p+0x60)=Bits(in.lod);Word(p+0x64)=in.expiry;
        Word(p+0x84)=123;Word(p+0x88)=in.owner;Word(p+0x8c)=in.order;
        U rect[4]{};
        Call(0x8b70d0,{p+24,0,p,0,P(rect),P(rect+2)},{p+12});
        for (U v:rect) Add(v);
        Word(sim+0x920)=tick;
        U item=Call(0x8b0e10,{},{b,p});
        Print(item+0x3c);
        Call(0x756ac0,{p});
    }
    void Remove(U id) {
        U target=0;
        for (U node=Word(b+0xcbc);node!=b+0xcb8;node=Word(node+4)) {
            U item=node-0x34;
            if (Word(item+0xc0)==id) target=item;
        }
        Call(0x8b10d0,{b},{target,1});
    }
    void Step(U focus) {
        Word(sim+0x920)=tick;Word(sim+0x9e0)=focus;
        Call(0x8b1180,{},{b});
    }
    void Snapshot() const {
        Add(Word(b+8));Add(Word(b+0xcc8));Add(taskcounts32::Count(0x8b28c0));
        for (U node=Word(b+0xcbc);node!=b+0xcb8;node=Word(node+4)) {
            U item=node-0x34;
            Add(Word(item+0xc0));Add(Word(item+0xcc));Add(Word(item+0xd0));Add(Byte(item+0xd4));
        }
        Add((Word(b+0xcd4)-Word(b+0xcd0))/0x90);Add((Word(b+0xce4)-Word(b+0xce0))/4);
    }
    void Exchange() {
        U added[4]{},removed[4]{};
        Call(0x8b16f0,{P(added)},{b,P(removed)});
        Add((added[2]-added[1])/0x90);Add((removed[2]-removed[1])/4);
        for (U p=added[1];p!=added[2];p+=0x90) Print(p);
        for (U p=removed[1];p!=removed[2];p+=4) Add(Word(p));
        if (added[1]) Call(0x871cd0,{added[1]},{added[2],0});
        for (U p:{added[1],removed[1]}) if (p) Call(0xbbc8a0,{},{p});
    }
    static void Check() {
        Require(!taskcounts32::Count(0x8b28c0) && !taskcounts32::Count(0x4fbff0));
    }
};
} // namespace decal

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (unsigned f:{0xb5ec70u,0xb5edb0u,0x1066240u,0x10662a0u,0x10662b0u,0x10813b0u}) Call(f);
    decal::Require(Call(0x7561c0)==0x1577d8c);
    decal::Require(bvser32::Lookup(0x154d59c)==0x18e6668 && bvser32::Word(0x18e6670)==0xd8);
    int result=decal::Run<decal::Original>(argc>1 ? std::atoi(argv[1]):256);
    Call(0x10b32c0);
    Call(0x109bca0);
    Call(0x109bc40);
    Call(0x109bbb0);
    return result;
}
