#include "bvser.h"
#include "client32.h"
#include "../wldrestart_fixture.h"

namespace wldrestart {
using bvser32::Word;
using bvser32::Slot;
static void Assign(U address,const std::string& value) {
    Call(0x405770,{0,address},{P(value.c_str()),U(value.size())});
}
struct Original {
    U armies;
    Original() {
        bvser32::Redirect();
        clients::Init();
        for (U f:{0xb5ea60,0x1068a30,0x106a780,0x106a7a0,0x106a7e0,0x106a800,
                  0x106a840,0x106a860,0x106a8a0,0xb661b0}) Call(f);
        U type=bvser32::Lookup(0x153bc08);
        armies=Call(Slot(type,6),{0,type});
    }
    void Test(Trial t) {
        U original[0xb4/4]{},session[0x568/4]{},copy[2]{},info=P(original),s=P(session);
        Word(0x18ca63c)=s;
        auto& phase=Word(0x18ca630);
        auto& pending=clients::Byte(0x18ca5e6);
        phase=t.Phase();
        pending=t.Pending();
        bool loading=Call(0xa812c0),active=Call(0xa812f0),playing=Call(0xa81300),stopping=Call(0xa81310);
        Call(0xa81330);
        int continued=int(phase);
        phase=t.Phase();
        Call(0xa81350);
        int afterExit=int(phase);
        phase=t.Phase();
        Call(0xa81390);
        Check(int(phase)==t.Phase());
        Check(Call(0x5e52f0,{},{info})==info);
        Call(Slot(armies,2),{0,armies},{info+0x44,t.Armies()});
        for (U j=0;j<t.Armies();++j) {
            U inserted[3]{};
            Call(0x404650,{0,0,0,0,t.Source(j),P(inserted)},{Word(info+0x48)+j*32});
        }
        Call(0xa74f90,{0,0,info+0x54},{t.Players()});
        for (U j=0;j<t.Players();++j) Assign(Word(info+0x58)+36*j+4,t.Player(j));
        Word(s+0x58)=15;
        Assign(s+0x40,t.Map());
        Word(s+0x4ac)=Word(info+0x58);
        Word(s+0x4b8)=t.Local();
        clients::Byte(s+0x4bd)=t.Record();
        Word(s+0x564)=t.Manager()?P(this):0;
        Call(Slot(info,3),{0,info},{P(copy)});
        for (int pass=0;pass<2;++pass) {
            Call(0xa80d00,{P(copy),0,0,0,s});
            Check(Word(s+0x38)==copy[0] && Word(s+0x3c)==copy[1] && Word(copy[1]+4)==2);
        }
        Call(0x5e5560,{P(copy)});
        Call(0xa81390);
        Query(loading,active,playing,stopping,continued,afterExit,pending,int(phase));
        Call(0xa82160);
        U launch=Word(0x18f069c);
        Check(launch && Word(launch+0x1c)==Word(s+0x38) && Word(launch+0x2c)==Word(s+0x564));
        Check(Word(Word(s+0x3c)+4)==2 && !(Word(launch+0x24)&0xffff00) && !Word(launch+0x30));
        U next=Word(s+0x38),p=Word(next+0x58);
        Check(p && Word(next+0x5c)==p+36 && !Word(p) && Word(p+32)==~0u);
        U manager=Word(launch+0x28),client=Call(0x5db7a0,{0,manager},{0});
        Check(Call(0x5db790,{0,manager})==1 && client);
        Check(std::string(clients::String(p+4))==clients::String(client+4));
        U count=(Word(next+0x4c)-Word(next+0x48))/32;
        for (U j=0;j<count;++j) {
            U set=Word(next+0x48)+32*j;
            Check(Call(0x4012e0,{},{set})==1 && (Call(0x4045a0,{0,0,set})&255));
        }
        Show(int(phase),clients::String(launch),clients::Byte(launch+0x24),
             Word(launch+0x2c),count,clients::String(client+4),Word(client+0x20),Word(client+0x24));
        Word(0x18f069c)=Word(0x18ca63c)=0;
        Call(0xa75020,{P(&launch)});
        Check(Word(Word(s+0x3c)+4)==1);
        Call(0x5e5560,{s+0x38});
        Call(0x4034a0,{0,s+0x40});
        Call(Slot(info,0),{0,info},{0});
    }
};
} // namespace wldrestart

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return wldrestart::Run<wldrestart::Original>(argc,argv);
}
