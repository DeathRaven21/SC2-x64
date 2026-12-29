// Verify fractional counters with the original executable's own formatter.
#define SC2_TEST_GAME_PRINTF
#include "statvalues.h"
#include "blueprint.h"
#include "../postgame_fixture.h"
#include <map>

namespace postgame {
using bvser32::Word;
struct Widget {
    U data[96]{};
    std::string text;
    Widget() { data[0x84/4]=1; }
};
static std::map<std::string,Widget> controls;
static const Input* active;
static Widget* __stdcall Control(U,const char* key) { return &controls[key]; }
static void __stdcall Label(Widget* w,stats32::Text* s,U,U) {
    auto label=s->c_str();
    w->text.assign(label,s->size);
    if (s->size<16) {
        std::memcpy(w->data+0x80/4,label,s->size+1);
        w->data[0x90/4]=s->size;
        w->data[0x94/4]=15;
    }
}
static U __cdecl TopColor() { return 0xff1f7055; }
static void __stdcall Icon(U) {}
static __attribute__((naked)) void ShowWidget() {
    asm("movl 4(%esp),%edx; movb %dl,120(%ecx); ret $8");
}
extern "C" U __cdecl Local(U address,const char* name) {
    stats32::Init(*reinterpret_cast<stats32::Text*>(address),name);
    return address;
}
static __attribute__((naked)) void Localize() {
    asm("pushl %edi; pushl 8(%esp); call _Local; addl $8,%esp; ret $4");
}
static __attribute__((naked)) void Stats() {
    asm("movl $0x892100,%eax; jmp *%eax");
}
static void __stdcall Launch(U,U i,U* data) {
    data[0x10/4]=i;
    data[0x24/4]=active->Team(i);
}
static U __cdecl Unranked() { return 0; }
struct Player {
    script32::State vm;
    U client[0x600/4]{}, armies[8]{}, army[8][0x250/4]{}, enemies[8]{},maps[8][3]{};
    U brain[0xc0/4]{};
    Player() {
        HookJump(0xb20fc0,reinterpret_cast<void*>(Control));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        HookJump(0xb17f00,reinterpret_cast<void*>(Icon));
        HookJump(0xb121c0,reinterpret_cast<void*>(ShowWidget));
        HookJump(0xb27a70,reinterpret_cast<void*>(Localize));
        HookJump(0xb27c40,reinterpret_cast<void*>(TopColor));
        HookJump(0xad4570,reinterpret_cast<void*>(Stats));
        HookJump(0xad8100,reinterpret_cast<void*>(Launch));
        HookJump(0xb05130,reinterpret_cast<void*>(Unranked));
        Call(0xcac680,{},{0x18f77e8});
        Call(0xcac520,{},{0x18f77dc});
        Call(0x892100,{0,0,0,0,0x18f77d0});
        Call(0xca5120,{},{0x18f76f8});
        Call(0xca76e0);
        for (U i=0;i<8;++i) Call(0x513eb0,{0,0,0,0,P(maps[i])});
        for (U a=0x18f7860;a<0x18f7880;a+=4) Word(a)=P(Control(0,"rank"));
    }
    U RowAddress(U i) {
        return Call(0xcac580,{0,0,0,0,0,0x18f77dc},{P(&i)});
    }
    void Set(U i,const char* key,float value) {
        stats32::Text text{};
        stats32::Init(text,key);
        Word(Call(0x513ee0,{0,P(&text)},{P(maps[i])}))=Raw(value);
        Call(0x4034a0,{0,P(&text)});
    }
    void Prepare(U i) {
        U row=RowAddress(i);
        stats32::Init(*reinterpret_cast<stats32::Text*>(row+4),active->Name(i).c_str());
        Word(row+0x6c)=P(maps[i]);
        blueprint32::Get(P(vm.wrapper),brain+8,("army"+std::to_string(i)).c_str());
        auto points=int(Call(0x829bb0,{},{P(brain)}));
        blueprint32::Release(brain+8);
        Set(i,"TotalScore",float(points));
        for (U k=0;k<14;++k) Set(i,counters[k],active->Value(i,k));
        U copy[3]{};
        Call(0xcac790,{},{P(copy),0x18f77e8});
        Call(0xca5210,{},{row,copy[0],copy[1],copy[2]});
    }
    Result Show(const Input& in) {
        active=&in;
        blueprint32::Run(vm,in.Script());
        client[0x4c0/4]=in.local;
        client[0x408/4]=P(armies);
        client[0x40c/4]=P(armies+in.players);
        for (U i=0;i<in.players;++i) {
            armies[i]=P(army[i]);
            army[i][0]=i;
            army[i][0x1e0/4]=in.Defeated(i);
            army[i][0x120/4]=P(enemies+i);
            army[i][0x124/4]=P(enemies+i+1);
            enemies[i]=0;
            for (U j=0;j<in.players;++j) if (in.Enemy(i,j)) enemies[i]|=1u<<j;
        }
        Word(0x18ca63c)=P(client);
        Word(0x18ca540)=0;
        Call(0xca6c60);
        Word(0x18ca63c)=0;
        for (U i=0;i<in.players;++i) Prepare(i);
        Result out;
        for (U i=0;i<in.players;++i) {
            stats32::Text name{};
            Call(0xca7c20,{},{P(&name),in.Faction(i)});
            out.players[i].faction=stats32::Take(name);
        }
        out.won=Word(0x18f78e4)&255;
        for (auto& item:controls) item.second=Widget{};
        Call(0xcaa130);
        for (U i=1;i<=15;++i) {
            auto prefix="p"+std::to_string(i)+"_";
            auto& side=i<=7?out.winners[i-1]:out.losers[i-8];
            side.name=controls[prefix+"name"].text;
            side.team=controls[prefix+"team"].text;
            side.score=controls[prefix+"score_val"].text;
            side.fraction=controls[prefix+"score"].data[0xa4/4];
        }
        U column=0;
        for (std::string category:{"_un_","_re_","_ra_"}) {
            Call(column==0?0xcab250:column==5?0xcab2d0:0xcab350);
            for (U j=1;j<=(category=="_ra_"?4u:5u);++j) {
                out.keys[column]=controls["label"+category+std::to_string(j)].text;
                for (U i=0;i<in.players;++i) {
                    auto& row=out.players[i];
                    auto prefix="p"+std::to_string(i+1)+category;
                    row.name=controls[prefix+"name"].text;
                    row.team=controls[prefix+"team"].text;
                    auto& w=controls[prefix+std::to_string(j)];
                    row.values[column]=w.text;
                    if (w.data[0xe8/4]==TopColor()) row.best|=1u<<column;
                }
                ++column;
            }
        }
        return out;
    }
};
} // namespace postgame

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues();
    return postgame::Run<postgame::Player>(argc,argv);
}
