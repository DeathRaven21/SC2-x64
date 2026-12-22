#include "frontend_scene.h"
#include "gsm_game.h"
#include "../skirmishplayers_fixture.h"

namespace skirmishplayers {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U voice,voiceVT[9],friends,friendsVT[21],context[0x360/4];
static U __cdecl Current() { return 1; }
static U __fastcall SubmitValue(U p,U,U player,U index) {
    Check(p==Word(0x18f60b4) && index==57);
    Submit(Word(player+0x10),Byte(player+0x28),Byte(player+0x35),Byte(player+0x2d));
    return 1;
}
static void __fastcall MuteValue(U p,U,U id,U on) { Check(p==0x18f0b38);Muted(id,on); }
static void __stdcall Mark(U p,U id) { Check(p==self && id==Word(self+0xbc));Starts(id); }
static void __fastcall Observer(U p,U,U) { Check(p==Word(0x18f60b4));ObserveRequest(); }
static void __fastcall PrepareTexture(const Text* path) { Texture(path->c_str()); }
static U __cdecl VoicePanel() { return P(&voice); }
static U __cdecl FriendsPanel() { return P(&friends); }
static void __fastcall On(U p) { Check(p==P(&voice) && Byte(0x18f0c18));Recording(true); }
static void __fastcall Off(U p) { Check(p==P(&voice) && !Byte(0x18f0c18));Recording(false); }
static void __fastcall Open(U p,U,const char* name,long long id) {
    Check(p==P(&friends) && !std::strcmp(name,"steamid"));
    Profile(id);
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Loc;
    frontend32::refresh=[](U p) { Refresh(reinterpret_cast<Text*>(p+0x58)->c_str()); };
    HookJump(0xaea870,reinterpret_cast<void*>(Current));
    HookJump(0xad65f0,reinterpret_cast<void*>(SubmitValue));
    HookJump(0xa9b0b0,reinterpret_cast<void*>(MuteValue));
    HookJump(0xc71400,reinterpret_cast<void*>(Mark));
    HookJump(0xad68c0,reinterpret_cast<void*>(Observer));
    HookJump(0xaf0ae0,reinterpret_cast<void*>(TestPing));
    HookJump(0xb28260,reinterpret_cast<void*>(PrepareTexture));
    // The platform objects only append to the comparison transcript.
    voice=P(voiceVT);
    voiceVT[7]=P(reinterpret_cast<void*>(On));
    voiceVT[8]=P(reinterpret_cast<void*>(Off));
    friends=P(friendsVT);
    friendsVT[20]=P(reinterpret_cast<void*>(Open));
    SetImport(0x10c5b30,reinterpret_cast<void*>(VoicePanel));
    SetImport(0x10c5b20,reinterpret_cast<void*>(FriendsPanel));
    Word(0x18f207c)=P(context);
}
struct Original {
    frontend32::Scene scene;
    frontend32::Control items[Count],source;
    U settings[0x60/4]{};
    Text& Path(U j) { return *reinterpret_cast<Text*>(items[Mic].Address()+0xa0+28*j); }
    Original() {
        Check(Call(0xc6d930)==self);
        gsmgame::Record game;
        U g=P(&game);
        Byte(g+0x80)=trial.Capacity();
        for (U j=0;j<4;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            auto id=trial.Id(j);
            std::memcpy(reinterpret_cast<void*>(p),&id,sizeof(id));
            Word(p+0x10)=57+j;
            Byte(p+0x28)=trial.Seat(j);
            Byte(p+0x2a)=trial.Human(j);
            Byte(p+0x2b)=!j && trial.Observer();
            Byte(p+0x2d)=trial.IsReady(j);
            Byte(p+0x35)=trial.Position(j);
            U out[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        if (trial.Host()) Word(0x18f60b4)=Call(0xad5420,{},{g,57});
        else {
            gsmplayer::Record me;
            Word(P(&me)+0x10)=57;
            auto s=Word(0x18f60b4)=Call(0xad53c0);
            Call(0xad8d50,{0,s},{1,g,P(&me)});
        }
        scene.Reset(true,true);
        Word(self)=scene.Address();
        Word(self+0xbc)=trial.Selected();
        Byte(self+0xb8)=Byte(0x18f0c18)=trial.VoiceOn();
        Byte(self+0x50)=trial.Multiplayer();
        Byte(0x18ca540)=trial.Controller();
        Byte(0x18f0c08)=1;
        Byte(P(context)+0x359)=trial.Overlay();
        for (U j=0;j<Count;++j) {
            items[j].Init(names[j]);
            items[j].Flag(0x78)=trial.Visible(j);
            scene.Add(items[j]);
        }
        for (U j=0;j<4;++j) stats32::Init(Path(j),"");
        Word(source.Address()+0x48)=P(settings);
        source.Flag(0x95)=trial.Checked();
    }
    void ReadSeat(int index) {
        gsmplayer::Record player;
        U p=P(&player);
        Word(p+0x10)=9000;
        bool ok=Call(0xc758d0,{0,0,0,0,0,U(index)},{p})&255;
        Read(ok,Word(p+0x10),Byte(p+0x28),Byte(p+0x35));
    }
    std::string Name(unsigned char i) {
        Text result{};
        Check(Call(0xc7d3b0,{},{P(&result),i})==P(&result));
        return stats32::Take(result);
    }
    void Step(int index,bool next) {
        if (next) Call(0xc7d090,{},{U(index)});
        else Call(0xc7d220,{},{self,U(index)});
    }
    void Act(Action a,int index,int key) {
        constexpr U handlers[]{0xc80670,0xc806f0,0xc80770,0xc807e0,0xc80850,0xc808d0,0xc80940};
        Word(P(settings)+0x5c)=index;
        U event[16]{};
        event[6]=key;
        Check(frontend32::Dispatch(handlers[a],source,event,"player source event"));
    }
    void Dump() {
        U mask=0;
        for (U j=0;j<Count;++j) if (items[j].Flag(0x78)) mask|=1u<<j;
        State(Word(self+0xbc),Byte(self+0xb8),mask,Word(self+0x88));
    }
    ~Original() {
        for (U j=0;j<4;++j) stats32::Take(Path(j));
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
};
} // namespace skirmishplayers
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmishplayers::Prepare();
    return skirmishplayers::Run<skirmishplayers::Original>(argc,argv);
}
