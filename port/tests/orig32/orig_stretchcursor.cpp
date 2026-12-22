#include "script_state.h"
#include "frontend_scene.h"
#include "../stretchcursor_fixture.h"

namespace stretchcursor {
using frontend32::Byte;
using frontend32::Word;
constexpr U self=0x18f4898;
static U wrapper,cleanup;
static frontend32::Scene scene;
static U world[0x568/4];
static void __cdecl Show(U p) { Check(p==scene.Address());events+='S'; }
static void __cdecl Hide(U p) { Check(p==scene.Address());events+='H'; }
static U __stdcall Open(const char* alias,const char* file) {
    Load(alias,file);
    return scene.Address();
}
static void __stdcall Close(const char* alias) { Remove(alias); }
static U __cdecl Lua() { return wrapper; }
static int __cdecl Exit(U handler) { cleanup=handler;return 0; }

struct Original {
    script32::State vm;
    frontend32::Control items[count];
    Original() {
        wrapper=P(vm.wrapper);
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca63c)=P(world);
        for (unsigned i=0;i<count;++i) items[i].Init(names[i]);
        Check(!vm.Run(prepare));
    }
    void CheckTrial(Trial t) {
        std::memset(reinterpret_cast<void*>(self),0,0x108);
        cleanup=0;
        Call(0x10918c0);
        Check(cleanup==0x10c0080 && Word(self)==0x13ad2bc && Word(self+0xf0)==0x80000000u);
        for (unsigned i=0;i<16;++i) Check(!Word(self+0x58+4*i));
        Check(!Byte(self+4) && !Call(0xc04380,{self}) && !Call(0xc04390,{self}) && !Call(0xc043a0));
        Byte(0x18ca540)=t.Pad();
        Byte(P(world)+0x560)=t.Hidden();
        scene.Reset(t.Visible(),t.Active());
        for (auto& e:items) {
            e.Flag(0x78)=1;
            scene.Add(e);
        }
        for (unsigned i=0;i<7;++i)
            Word(0x151df24+4*i)=defaults[i];
        Word(self+0x50)=Word(self+0x54)=Word(self+0xf0)=Word(self+0x104)=1;
        Word(self+0x100)=1+(t.i%2);
        Check(Call(0xc04380,{self})==1+t.i%2);
        Check(!vm.Run(t.Init().c_str()));
        Call(0xc046b0,{0,self});
        Check(!vm.Run("assert(step==3)") && !vm.Top());
        Check(!Word(self+0x50) && !Word(self+0x54) && !Call(0xc04380,{self}) && !Word(self+0x104));
        Check(Word(self+0xf0)==0x80000000u && Word(self+12)==(t.Pad()?scene.Address():0));
        for (unsigned i=0;i<count;++i) {
            Check(Word(self+offsets[i])==(t.Pad()?items[i].Address():0));
            Check(items[i].Flag(0x78)==(!t.Pad() || (i!=0 && i!=13)));
        }
        for (unsigned off:{0xa8,0xbc}) Check(Word(self+off)==(t.Pad()?wrapper:0));
        PrintSettings(Word(0x151df24),Word(0x151df28),
            {Word(0x151df2c),Word(0x151df30),Word(0x151df34),Word(0x151df38),Word(0x151df3c),
             Word(self+0x98),Word(self+0x9c),Word(self+0xa0),Word(self+0xa4)});
        auto record=[] { State(Byte(self+4),scene.Visible(),Call(0xc04370)&255); };
        record();
        Call(0xc06f30,{0,U(t.Show())});
        record();
        Call(0xc06c60,{0,0,0,0,self},{0});
        record();
        Byte(P(world)+0x560)=!t.Hidden();
        Call(0xc06c60,{0,0,0,0,self},{1});
        record();
        Call(0xc051a0,{0,self});
        for (unsigned i:{8,12,16,20,24,208}) Check(!Word(self+i));
        record();
        Call(cleanup);
        Check(!vm.Top());
    }
    const U defaults[7]{0xff00ff00u,0xff00ff00u,Bits(10),Bits(20),Bits(10),Bits(400),Bits(250)};
};
} // namespace stretchcursor
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    frontend32::Prepare();
    stats32::PrepareValues(true);
    Call(0x1065f10);
    HookJump(0xefdfec,reinterpret_cast<void*>(stretchcursor::Exit));
    HookJump(0xac1100,reinterpret_cast<void*>(stretchcursor::Lua));
    HookJump(0xb26ad0,reinterpret_cast<void*>(stretchcursor::Open));
    HookJump(0xb26c20,reinterpret_cast<void*>(stretchcursor::Close));
    int result=stretchcursor::Run<stretchcursor::Original>(argc,argv);
    Call(0x109b920);
    return result;
}
