#include "campaign_display.h"
#include "scene_movie.h"
#include "../campaignoperation_fixture.h"

namespace campaignoperation {
using campaignmenu::Word;
using campaignmenu::Byte;
using campaignmenu::self;
using stats32::Text;
using campaigndisplay::Node;
inline std::string labels[2];
static void __stdcall Label(U owner,const Text* value,U a,U b) {
    auto* name=reinterpret_cast<Text*>(owner+0x58);
    Check(!a && !b);
    labels[std::strcmp(name->c_str(),names[0])?1:0]=value->c_str();
}
static void __fastcall Prepare(Text* path) { Prepared(path->c_str()); }
static void __cdecl Refresh() {}

struct Original : campaignmenu::Original {
    Node controls[7];
    U movie[0xb0/4]{};
    Text& Name() { return *reinterpret_cast<Text*>(movie+0x58/4); }
    Text& Path() { return *reinterpret_cast<Text*>(movie+0x88/4); }
    Original() {
        using namespace campaigndisplay;
        game=&vm;
        prefs[0]=P(prefvt);
        prefvt[16]=P(reinterpret_cast<void*>(Read));
        HookJump(0xaca9b0,reinterpret_cast<void*>(Preferences));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(campaignoperation::Label));
        HookJump(0xb28260,reinterpret_cast<void*>(campaignoperation::Prepare));
        HookJump(0xb10000,reinterpret_cast<void*>(Refresh));
        scenemovie::MovieHost::Setup();
        stats32::PrepareValues(true);
        for (int j=0;j<7;++j) {
            stats32::Init(controls[j].Name(),campaignoperation::names[j]);
            panels[0].Add(j==2?movie:controls[j].data);
        }
        stats32::Init(Name(),campaignoperation::names[2]);
        Word(self)=P(panels[0].scene);
        reftest::Text key;
        key.assign("SC2_CA_U03",10);
        U result[2]{};
        Call(0x7b04e0,{P(&key)},{self+0x5c,P(result)});
        Word(0x18f2504)=U(-1);
        Check(!vm.Run(campaignoperation::setup));
    }
    ~Original() { stats32::Take(Name()); }
    void Test(Case t) {
        scenemovie::MovieHost data(t.i);
        Check(!vm.Run(t.Script().c_str()));
        Call(0x422870,{0,self+0x44});
        Call(0x46f8c0,{},{vm.Get(),P("info")});
        Call(0x46f450,{0,self+0x44},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Call(0x405770,{0,self+8},{P(t.Faction()),U(std::strlen(t.Faction()))});
        Call(0x405770,{0,self+0x24},{P("PREV"),4});
        Word(self+0x40)=2;
        Word(0x18ca540)=t.Controller();
        labels[0].clear();labels[1].clear();
        stats32::Init(Path(),"");
        Byte(P(movie)+0x78)=1;
        Byte(P(movie)+0x80)=t.Loop();
        Byte(P(movie)+0xa4)=0;
        auto select=[&](int requested) {
            Call(0xc2cbc0,{},{self,U(requested)});
            auto* op=reinterpret_cast<const Text*>(self+0x24);
            State(int(Word(self+0x40)),op->c_str(),Byte(P(movie)+0x78),Byte(P(movie)+0xa4),
                  Path().c_str(),labels[0].c_str(),labels[1].c_str());
        };
        select(t.First());select(t.Second());
        if (t.Replace()) { Check(!vm.Run("changeMovie()"));select(1); }
        Check(!vm.Run("clearMovies()"));
        select(0);
        Call(0x46f8c0,{},{vm.Get(),P("trace")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x4a1c90,{vm.Get()})));
        Call(0x426690,{},{vm.Get(),1});
        Check(!vm.Top());
        stats32::Take(Path());
        auto& player=movie[0x84/4];
        if (player) {
            Call(Word(Word(player)),{0,player},{1});
            player=0;
        }
    }
};
} // namespace campaignoperation

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return campaignoperation::Run<campaignoperation::Original>(argc,argv);
}