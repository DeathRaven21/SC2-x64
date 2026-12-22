#include "gsm_game.h"
#include "statvalues.h"
#include "../boardscores_fixture.h"

namespace boardscores {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U slots[29]{},service=P(slots),appSlots[5]{},app=P(appSlots);
static U __cdecl NoAccount() { return 0; }
static U __cdecl Stats() { return P(&service); }
static U __cdecl Apps() { return P(&app); }
static const char* __thiscall Locale(U) { return nullptr; }
static Id __thiscall Find(U,const char*,U,U) { return 0; }
static Id __thiscall Put(U,Id board,U mode,int score,U details,U count) {
    Check(!details && !count);
    Write(reinterpret_cast<const char*>(U(board)),mode,score);
    return 0;
}
static void __cdecl Log(const char* message,...) {
    if (std::strncmp(message,"Writing out ",12)) Message(message);
}
static U __cdecl Setup() { return 0x18f95a0; }
static U __stdcall Load(U,U,U) { return 0; }
static void Redirect() {
    bvser32::Redirect();
    slots[20]=P((void*)Find);
    slots[28]=P((void*)Put);
    appSlots[4]=P((void*)Locale);
    SetImport(0x10c5b30,(void*)NoAccount);
    SetImport(0x10c5b14,(void*)Stats);
    SetImport(0x10c5b2c,(void*)Apps);
    HookJump(0xaff250,(void*)Setup);
    HookJump(0xac1c80,(void*)Load);
    HookJump(0xb7d2b0,(void*)Log);
}
struct Original {
    gsmgame::Record game;
    U owner[16]{},self=P(owner),player=0;
    U provider[0x670/4]{},profile[20]{},stats[181][7]{};
    U record[0x114/4]{};
    stats32::Text& Text() { return *reinterpret_cast<stats32::Text*>(record); }
    explicit Original(Trial t) {
        Word(0x18f207c)=P(provider);
        Word(P(provider)+0x654)=P(profile);
        Word(P(provider)+0x2c)=Bits(t.Wait());
        profile[4]=P(stats);
        profile[5]=181;
        stats[101][4]=Bits(t.Rating());
        stats[178][4]=Bits(t.Rating()+59.f);
        Byte(P(profile)+0x18)=t.PlayerStats();
        Byte(0x18f2340)=t.Loaded();
        Word(0x18f959c)=1;
        Word(0x18f95a4)=P(record);
        Word(0x18f95a8)=P(record)+sizeof record;
        stats32::Init(Text(),"Test Map");
        Check(Call(0xb06530,{},{self})==self);
        if (t.Loaded()) Call(0xb09870,{self});
        Byte(0x18f2340)=t.Enabled();
        for (U group=0;group<5;++group) {
            U end=Word(self+group*12+4),it=Word(end);
            while (it!=end) {
                U h=Word(it+16);
                const char* name=reinterpret_cast<const char*>(Call(0xb0b170,{h}));
                if (!std::strcmp(name,t.Omit())) {
                    U next=it,out=0;
                    Call(0xb0df00,{0,0,P(&next)});
                    Call(0xaff130,{0,h},{1});
                    Call(0xb0d7c0,{0,0,0,0,self+group*12,P(&out)},{it,next});
                    Check(out==next);
                    it=next;
                    continue;
                }
                Word(h+8)=P(name);
                Word(h+12)=0;
                Word(h+0x8c)=U(t.Start(name));
                Byte(h+0x10)=t.Ready() || std::strcmp(name,"Patch_1.25")!=0;
                Call(0xb0df00,{0,0,P(&it)});
            }
        }
        U g=P(&game);
        Byte(g+0xd1)=!t.Single();
        Byte(g+0x1a5)=t.Ranked();
        Word(g+0xc0)=t.Rounds();
        Call(0x405770,{0,g+0x48},{P(t.Map()),U(std::strlen(t.Map()))});
        Call(0x405770,{0,g+0xa0},{P(t.Victory()),U(std::strlen(t.Victory()))});
        if (t.Options()) gsmgame::Option(g,"option");
        for (U j=0;j<t.Players();++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=t.PlayerId(j);
            Word(p+0x14)=U(t.Army(j));
            Word(p+0x24)=U(t.Team(j));
            Byte(p+0x28)=j;
            Byte(p+0x29)=t.Faction(j);
            Byte(p+0x2a)=t.Human(j);
            Byte(p+0x2b)=t.Observer(j);
            U out[2]{};
            Check(Call(0xadd560,{g+24,0,0,0,P(out)},{P(&pair)})==P(out));
            if (j==t.Local()) player=out[0]+16;
        }
    }
    ~Original() {
        Call(0xb06660,{},{self});
        for (U group=0;group<5;++group) Call(0xb06630,{self+group*12});
        stats32::Take(Text());
        Word(0x18f207c)=0;
        Word(0x18f959c)=Word(0x18f95a4)=Word(0x18f95a8)=0;
    }
    void Ready() { Call(0xb09880,{0,0,0,0,self}); }
    void Submit(Trial t) {
        U s[0x68/4]{};
        U offsets[]{8,12,16,24,48,60,68};
        for (U k=0;k<7;++k) Word(P(s)+offsets[k])=Bits(t.Sample(k));
        Byte(P(s)+0x5c)=t.Won();
        Call(0xb098a0,{0,player},{self,P(&game),P(s)});
        if (t.i%13==4 && t.Loaded() && t.Ready())
            Call(0xb0a010,{0,t.Index(),0,0,0,self},{P(s)});
    }
};
} // namespace boardscores
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    boardscores::Redirect();
    return boardscores::Run<boardscores::Original>(argc,argv);
}
