#include "campaign_menu.h"
#include "scene_movie.h"
#include "../summaryscore_fixture.h"

namespace summaryscore {
using campaignmenu::Byte;
using campaignmenu::Word;
using stats32::Text;
constexpr U self=0x18f32d8;
struct Node {
    U data[64]{};
    std::string text;
    Text& Name() { return *reinterpret_cast<Text*>(data+0x58/4); }
    Text& Path() { return *reinterpret_cast<Text*>(data+0x88/4); }
};
static Trial trial{};
static U __cdecl Valid() { std::printf(" valid");return trial.Valid(); }
static void __cdecl Draw() { Objectives(); }
static void __stdcall Label(Node* node,const Text* value,U a,U b) {
    Check(!a && !b);
    node->text=value->c_str();
}
extern "C" __attribute__((used)) U __cdecl ScoreTooltip(const char* group,const char* key,Text* out) {
    stats32::Init(*out,Lookup(group,key).c_str());
    return P(out);
}
static __attribute__((naked)) void Translate() {
    asm volatile("pushl 4(%esp);pushl %edi;pushl %ecx;call _ScoreTooltip;addl $12,%esp;ret $4");
}
extern "C" __attribute__((used)) void __cdecl ScoreImage(Node* node,const char* path) {
    node->text=path;
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl 4(%esp);pushl %edi;call _ScoreImage;addl $8,%esp;ret $4");
}

struct Original {
    script32::State vm;
    U scene[24]{},layers[count]{},player[0x568/4]{},army[0x200/4]{},armies[2]{},session{};
    Node items[count];
    Original() {
        campaignmenu::wrapper=P(vm.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(campaignmenu::State));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        HookJump(0xb27a70,reinterpret_cast<void*>(Translate));
        HookJump(0xb17f00,reinterpret_cast<void*>(Image));
        HookJump(0xbbf3e0,reinterpret_cast<void*>(Draw));
        HookJump(0xaea870,reinterpret_cast<void*>(Valid));
        scenemovie::MovieHost::Setup();
        stats32::PrepareValues(true);
        Check(!vm.Run(setup));
        Check(Call(0xbbcb40)==self);
        Word(self)=P(scene);
        Word(0x18ca63c)=P(player);
        Word(0x18f60b4)=P(&session);
        Word(0x18f2504)=U(-1);
        scene[2]=P(layers);scene[4]=P(layers+count);
        player[0x4c0/4]=1;
        player[0x408/4]=P(armies);
        armies[1]=P(army);
        for (int j=0;j<count;++j) stats32::Init(items[j].Name(),Name(j).c_str());
    }
    ~Original() {
        for (auto& item:items) stats32::Take(item.Name());
        Call(0xbbcbd0);
        Word(0x18ca63c)=Word(0x18f60b4)=0;
    }
    void Test(Trial t) {
        trial=t;
        Check(!vm.Run(t.Script().c_str()));
        auto op=t.Operation();
        Call(0x405770,{0,self+8},{P(op.c_str()),U(op.size())});
        Word(self+0x38)=t.Level();
        Byte(0x18ca540)=t.Pad();
        player[0x474/4]=t.Tick();
        player[0x47c/4]=scenemovie::Bits(t.Fraction());
        army[0x188/4]=t.Faction();
        scene[3]=scene[2];
        for (int j=0;j<count;++j) {
            auto& node=items[j];
            node.text.clear();
            Byte(P(&node)+0x78)=1;
            if (t.Present(j)) { Word(scene[3])=P(&node);scene[3]+=4; }
        }
        scenemovie::MovieHost movies(t.i);
        Node& movie=items[2];
        stats32::Init(movie.Path(),"");
        Byte(P(&movie)+0x80)=t.Loop();
        Byte(P(&movie)+0xa4)=0;
        Call(0xbbd5b0);
        for (auto& item:items) Item(Byte(P(&item)+0x78),item.text.c_str());
        Call(0x46f8c0,{},{vm.Get(),P("trace")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x4a1c90,{vm.Get()})));
        Call(0x426690,{},{vm.Get(),1});
        Check(!vm.Top());
        stats32::Take(movie.Path());
        auto& handle=movie.data[0x84/4];
        if (handle) {
            Call(Word(Word(handle)),{0,handle},{1});
            handle=0;
        }
    }
};
} // namespace summaryscore

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return summaryscore::Run<summaryscore::Original>(argc,argv);
}
