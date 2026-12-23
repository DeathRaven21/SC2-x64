#include "frontend_scene.h"
#include "gsm_game.h"
#include "../mpdata_fixture.h"

namespace mpdata {
using frontend32::Word;
using frontend32::Byte;
static constexpr U owner=0x18f76f8;
static U release;
static int __cdecl RegisterExit(U entry) { release=entry;return 0; }
static U __cdecl NoRating() { return Rating(); }
template<class F>
static void Walk(U node,U head,const F& f) {
    if (node==head) return;
    Walk(Word(node),head,f);
    f(node);
    Walk(Word(node+8),head,f);
}
template<class F>
static void Walk(U map,const F& f) {
    U head=Word(map+4);
    Walk(Word(head+4),head,f);
}
struct Original {
    Trial t;
    U actor=0,world[0x580/4]{},armies[count][0x1e4/4]{},list[count]{},mask[count]{};
    frontend32::Control sides[2];
    explicit Original(Trial state):t(state) {
        std::memset(reinterpret_cast<void*>(owner),0,0x1f0);
        Call(0x1094dd0);
        Check(release==0x10c0f60);
        for (U j=0;j<2;++j) Word(0x18f7860+4*j)=sides[j].Address();
        Byte(0x18ca540)=t.Pad();
        gsmgame::Record game;
        for (U j=0;j<count;++j) {
            if (t.Seed(j)) {
                U p=Call(0xcac580,{0,0,0,0,0,0x18f77dc},{P(&j)});
                Word(p+0x64)=Bits(t.Score(j));
            }
            if (!t.Exists(j)) continue;
            gsmgame::PlayerPair entry{U(j),{}};
            U data=P(&entry.data),out[2]{};
            Word(data+0x10)=t.Player(j);
            Word(data+0x24)=U(t.Team(j));
            Byte(data+0x28)=j;
            Check(Call(0xadd560,{P(&game)+24,0,0,0,P(out)},{P(&entry)})==P(out));
        }
        actor=Call(0xad5420,{},{P(&game),0});
        Check(actor);
        Word(P(world)+0x564)=actor;
    }
    ~Original() {
        Word(0x18ca63c)=0;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
        Call(release);
    }
    void Refresh(U pass) {
        U table=P(world)+0x568;
        Call(0x892100,{0,0,0,0,table});
        for (U j=0;j<count;++j) if (t.Scores(pass,j)) {
            int index=t.Index(pass,j);
            U row=Call(0x87f980,{0,table},{P(&index)});
            stats32::Text key{};
            stats32::Init(key,Label(pass));
            Word(Call(0x513ee0,{0,P(&key)},{row}))=Bits(t.Value(pass,j));
            stats32::Take(key);
        }
        for (U j=0;j<t.Armies(pass);++j) {
            U a=list[j]=P(armies[j]);
            Word(a)=j;
            Byte(a+0x1e0)=!t.Alive(pass,j);
            mask[j]=t.Enemies(pass,j);
            Word(a+0x120)=P(&mask[j]);
            Word(a+0x124)=P(&mask[j]+1);
        }
        Word(P(world)+0x408)=P(list);
        Word(P(world)+0x40c)=P(list+t.Armies(pass));
        Word(P(world)+0x4c0)=t.Focus(pass);
        Word(0x18ca63c)=t.World(pass)?P(world):0;
        Call(0xca6c60);
        Call(0x871830,{table});
        Status(Byte(0x18f77c6),Byte(0x18f78e4),Word(0x18f7810),Word(0x18f77e4),Word(0x18f77d8));
        Walk(0x18f77dc,[](U node){
            U p=node+16;
            // 0xca5120 leaves +6c uninitialized on non-static rows. Check
            // the pointer only on rows assigned a table by 0xca6d2d.
            U counters=0;
            if (Word(node+12)<Word(0x18f77d8)) Walk(0x18f77d0,[&](U score){
                if (Word(score+12)==Word(node+12)) counters=score+16;
            });
            if (counters) Check(Word(p+0x6c)==counters);
            Player(int(Word(node+12)),Word(p),int(Word(p+0x68)),Word(p+0x64),counters!=0);
        });
        Walk(0x18f77d0,[](U node){
            Walk(node+16,[&](U item){
                std::printf(" s%d/%s/%08x",int(Word(node+12)),gsmgame::Text(item+12).c_str(),Word(item+40));
            });
        });
        for (U column:{0x18f77b0u,0x18f7790u,0x18f77a0u}) {
            std::printf(" |%u",(Word(column+8)-Word(column))/4);
            for (U p=Word(column);p!=Word(column+4);p+=4) std::printf(" %d",int(Word(Word(p)-4)));
        }
    }
};
} // namespace mpdata
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    HookJump(0xefdfec,reinterpret_cast<void*>(mpdata::RegisterExit));
    HookJump(0xb05130,reinterpret_cast<void*>(mpdata::NoRating));
    return mpdata::Run<mpdata::Original>(argc,argv);
}
