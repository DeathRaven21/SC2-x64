#include "frontend_scene.h"
#include "gsm_game.h"
#include "vfs.h"
#include "script_state.h"
#include "../mpdetails_fixture.h"

namespace mpdetails {
using frontend32::Word;
using frontend32::Byte;
constexpr U owner=0x18f76f8;
static U release;
static int __cdecl RegisterExit(U fn) { release=fn;return 0; }
static U ids[3]{},names[8]{},account=P(ids),friends=P(names);
static U __cdecl Account() { return P(&account); }
static U __cdecl Friends() { return P(&friends); }
static U __thiscall GetID(U self,U* id) {
    Check(self==P(&account));
    id[0]=123;id[1]=456;
    return P(id);
}
static const char* __thiscall GetName(U self,U low,U high) {
    Check(self==P(&friends) && low==123 && high==456);
    return name;
}
static void __stdcall SetText(U control,const stats32::Text* text,U a,U b) {
    Check(!a && !b && gsmgame::Text(control+0x58)==alias);
    Label(text->c_str());
}
static void Prepare() {
    ids[2]=P(reinterpret_cast<void*>(GetID));
    names[7]=P(reinterpret_cast<void*>(GetName));
    Word(0x10c5b30)=P(reinterpret_cast<void*>(Account));
    Word(0x10c5b20)=P(reinterpret_cast<void*>(Friends));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetText));
    HookJump(0xefdfec,reinterpret_cast<void*>(RegisterExit));
}
static void Dump(U node,U end) {
    if (node==end) return;
    Dump(Word(node),end);
    Value(gsmgame::Text(node+12),Word(node+40));
    Dump(Word(node+8),end);
}
static void Play(Trial t) {
    std::memset(reinterpret_cast<void*>(owner),0,0x1f0);
    Call(0x1094dd0);
    Check(release==0x10c0f60);
    U world[0x580/4]{},row[count]{};
    unsigned char platform[0x360]{};
    frontend32::Scene scene;
    frontend32::Control label;
    scene.Reset(true,true);
    label.Init(alias);scene.Add(label);
    platform[0x359]=t.Platform();
    Word(0x18f207c)=P(platform);
    Word(0x18ca63c)=P(world);
    Word(0x18f77bc)=scene.Address();
    Byte(0x18ca540)=t.Pad();
    gsmgame::Record game;
    for (U j=0;j<count;++j) {
        stats32::Text category{};
        stats32::Init(category,keys[j]);
        Word(Call(0xcac6e0,{0,P(&category)},{0x18f77e8}))=categories[j];
        stats32::Take(category);
        U p=row[j]=Call(0xcac580,{0,0,0,0,0,0x18f77dc},{P(&j)});
        U source=Word(p+0x6c)=Call(0x87f980,{0,0x18f77d0},{P(&j)});
        for (U k=0;k<count;++k) if (t.Has(j,k)) {
            stats32::Text key{};
            stats32::Init(key,keys[k]);
            Word(Call(0x513ee0,{0,P(&key)},{source}))=t.Value(j,k);
            stats32::Take(key);
        }
        if (!t.Present(j)) continue;
        gsmgame::PlayerPair entry{U(j),{}};
        U data=P(&entry.data),out[2]{};
        if (t.sparse) {
            Word(data+0x10)=t.Player(j);
            Word(data+0x24)=U(t.Team(j));
            Byte(data+0x28)=static_cast<unsigned char>(j);
        }
        Word(data+0x14)=t.Index(j);
        Word(data+0x1c)=t.Color(j);
        Byte(data+0x29)=t.Faction(j);
        Byte(data+0x2b)=t.Observer(j);
        auto player=t.Name(j);
        Call(0x405770,{0,data+0x40},{P(player.data()),U(player.size())});
        Check(Call(0xadd560,{P(&game)+24,0,0,0,P(out)},{P(&entry)})==P(out));
    }
    U actor=Word(P(world)+0x564)=Call(0xad5420,{},{P(&game),0});
    Check(actor);
    if (t.sparse) {
        // Match 0xca6d51..0xca6dad. ReadSlot misses seat one and
        // leaves its default player intact, even though army one exists.
        gsmplayer::Record player;
        Check(!(Call(0xad8100,{},{actor,1,P(&player)})&255));
        Word(row[1])=Word(P(&player)+0x10);
        Word(row[1]+0x68)=Word(P(&player)+0x24);
        Seat(false,Word(row[1]),int(Word(row[1]+0x68)));
    }
    Call(0xca7d80);
    if (t.sparse) Seat(true,Word(row[1]),int(Word(row[1]+0x68)));
    U temp[3]{};
    Check(Call(0xca8380,{},{P(temp),0x18f77e8})==P(temp));
    Call(0xca5210,{},{row[0],temp[0],temp[1],temp[2]});
    for (U j=0;j<count;++j) {
        U p=row[j];
        Row(j,gsmgame::Text(p+4),Word(p+0x24),int(Word(p+0x60)),gsmgame::Text(p+0x28),gsmgame::Text(p+0x44));
        for (U map:{Word(p+0x6c),p+0x70,p+0x7c,p+0x88}) {
            std::printf(" |");
            U end=Word(map+4);
            Dump(Word(end+4),end);
        }
    }
    Word(0x18ca63c)=Word(0x18f207c)=0;
    Call(bvser32::Slot(actor,2),{0,actor},{1});
    Call(release);
}
} // namespace mpdetails
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    Call(0x1065f10);
    int result;
    {
        mpdetails::Palette palette;
        vfs32::Vfs mounts({},".");
        mounts.Add(palette.directory.c_str(),"/lua/common",true);
        script32::State state;
        mpdetails::Prepare();
        bvser32::Word(0x18ca654)=P(state.wrapper);
        result=mpdetails::Run(argc,argv,mpdetails::Play);
        mpdetails::Check(state.Top()==0);
        bvser32::Word(0x18ca654)=0;
    }
    Call(0x109b920);
    disk32::Finish();
    return result;
}
