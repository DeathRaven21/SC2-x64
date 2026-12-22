#include "bvser.h"
#include "../leaderhandle_fixture.h"

namespace leaderhandle {
using bvser32::Word;
static unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
static ID Wide(U lo,U hi) { return lo|(ID(hi)<<32); }
static ID Wide(U address) { return Wide(Word(address),Word(address+4)); }
static U users[3]{},stats[29]{},user=P(users),service=P(stats);
static U __cdecl Account() { return Player()?P(&user):0; }
static U __cdecl Stats() { return P(&service); }
static U __thiscall GetID(U self,U* id) {
    Check(self==P(&user));
    id[0]=U(Player());
    id[1]=U(Player()>>32);
    return P(id);
}
static ID __thiscall Search(U self,const char* name,U order,U display) {
    Check(self==P(&service));
    return Find(name,order,display);
}
static const char* __thiscall GetName(U self,U low,U high) {
    static std::string value;
    Check(self==P(&service));
    value=Name(Wide(low,high));
    return value.c_str();
}
static ID __thiscall GetRows(U self,U low,U high,int kind,int first,int last) {
    Check(self==P(&service));
    return Download(Wide(low,high),kind,first,last);
}
static U __thiscall GetRow(U self,U low,U high,int index,U* entry,U extra,U count) {
    Check(self==P(&service) && !extra && !count);
    Read(Wide(low,high),index);
    entry[0]=U(Player());entry[1]=U(Player()>>32);
    entry[2]=55;entry[3]=U(Score());entry[4]=6;
    return 1;
}
static ID __thiscall Submit(U self,U low,U high,U method,int score,U extra,U count) {
    Check(self==P(&service) && !extra && !count);
    Write(Wide(low,high),method,score);
    return 0;
}
template<bool add> static void __cdecl Register(U handler,U lo,U hi) {
    Check(Wide(handler+16)==Wide(lo,hi));
    Listen(Word(handler+8),Wide(lo,hi),add);
}
static void __cdecl Print(const char* pattern,const char* name) {
    char text[256];
    std::snprintf(text,sizeof text,pattern,name);
    Log(text);
}
static void Redirect() {
    users[2]=P(reinterpret_cast<void*>(&GetID));
    stats[20]=P(reinterpret_cast<void*>(&Search));
    stats[22]=P(reinterpret_cast<void*>(&GetName));
    stats[26]=P(reinterpret_cast<void*>(&GetRows));
    stats[27]=P(reinterpret_cast<void*>(&GetRow));
    stats[28]=P(reinterpret_cast<void*>(&Submit));
    Word(0x10c5b30)=P(reinterpret_cast<void*>(&Account));
    Word(0x10c5b14)=P(reinterpret_cast<void*>(&Stats));
    Word(0x10c5b18)=P(reinterpret_cast<void*>(&Register<true>));
    Word(0x10c5b1c)=P(reinterpret_cast<void*>(&Register<false>));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Print));
}
struct Original {
    U data[0x98/4]{},actor=P(data);
    Original() {
        Byte(0x18ca64e)=Byte(0x18ca64f)=Byte(0x18ca668)=Byte(0x18ca669)=0;
        Byte(0x18f2341)=Available();
        std::strcpy(reinterpret_cast<char*>(0x18ca670),Custom());
        Check(Call(0xaff090,{},{actor})==actor);
        Check(Call(0xb0c2c0,{0,actor+0x40})==16 && Call(0xb0c3d0,{0,actor+0x60})==24);
        U copy[8]{};
        Call(0xb0c2d0,{P(copy)});
        Check(!std::memcmp(copy,data+0x60/4,sizeof copy));
    }
    ~Original() {
        if (trial&1) {
            Call(0xb0c340,{actor+0x60});
            Call(0xb0c230,{actor+0x40});
            Word(actor+0x70)=Word(actor+0x74)=Word(actor+0x50)=Word(actor+0x54)=0;
        }
        Check(Call(0xaff130,{0,actor},{0})==actor);
    }
    void Request(const char* name,bool prefix) {
        U info[11]{},copy[11]{};
        if (prefix) Check(Call(0xafef90,{0,P("Uni"),Display()?2u:3u},{P(info),P(name)})==P(info));
        else Check(Call(0xaff040,{0,0,0,0,P(info),P(name)})==P(info));
        copy[7]=15;
        Check(Call(0xb0b030,{0,0,0,0,P(copy),P(info)})==P(copy));
        Call(0xb0af20,{0,actor},{copy[0],copy[1],copy[2],copy[3],copy[4],copy[5],
                                 copy[6],copy[7],copy[8],copy[9],copy[10]});
        Call(0xaff150,{0,0,0,0,P(info)});
        Check(info[6]==0 && info[7]==15);
    }
    ID Pending(bool rows) const { return Wide(actor+(rows?0x70:0x50)); }
    void FindResult(bool wrong) {
        U result[4]{U(Board()),U(Board()>>32),Found()};
        ID call=Pending(false)+U(wrong);
        U handler=actor+0x40;
        if (!wrong && Simple()) Call(0xb0c260,{0,handler},{P(result)});
        else Call(0xb0c280,{0,handler},{P(result),Error(),U(call),U(call>>32)});
    }
    void DownloadResult(bool wrong) {
        U result[6]{U(Board()),U(Board()>>32),U(Entries()),U(Entries()>>32),U(Count())};
        ID call=Pending(true)+U(wrong);
        U handler=actor+0x60;
        if (!wrong && Simple()) Call(0xb0c370,{0,handler},{P(result)});
        else Call(0xb0c390,{0,handler},{P(result),DownloadError(),U(call),U(call>>32)});
    }
    void WriteValue(int value) { Call(0xb0b0a0,{0,0,0,0,actor},{U(value)}); }
    void Increment() { Call(0xb0b0f0,{0,0,0,0,actor}); }
    void ShowState() {
        U copy[5]{};
        Call(0xb0b070,{P(copy),actor});
        auto* name=reinterpret_cast<const char*>(Call(0xb0b170,{actor}));
        Show(name,Call(0xb0b060,{actor})&255,Wide(actor+8),Wide(P(copy)),int(copy[2]),int(copy[3]),int(copy[4]),
             Pending(false),Pending(true),Byte(0x18ca64e),Byte(0x18ca64f),Byte(0x18ca668),Byte(0x18ca669));
    }
};
} // namespace leaderhandle
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    leaderhandle::Redirect();
    return leaderhandle::Run<leaderhandle::Original>(argc,argv);
}
