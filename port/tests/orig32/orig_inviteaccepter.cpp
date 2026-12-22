#include "game_finder.h"
#include "../inviteaccepter_fixture.h"

namespace inviteaccepter {
using gamefinder32::B;
using gamefinder32::Word;
using gamefinder32::Func;
inline Trial* trial=nullptr;
inline U self=0,local=0,users[3]{},friends=0,slots[8]{},connector[2]{};
inline std::uint16_t& Done() { return *reinterpret_cast<std::uint16_t*>(0x18f2106); }
inline std::uint16_t& Sequence() { return *reinterpret_cast<std::uint16_t*>(0x18f2108); }
inline U __cdecl User() { return trial->UserPresent()?P(&local):0; }
inline U __cdecl Friends() { return P(&friends); }
inline Id* __thiscall GetId(void*,Id* out) { *out=trial->User();return out; }
inline const char* __thiscall Persona(void*,Id id) {
    static std::string name;
    name=trial->Name(id);
    return name.c_str();
}
inline void __stdcall Queue(U player,U direct,Id sender,Id lobby) {
    trial->Record(lobby,sender,direct,gamefinder32::WideAt(player),Word(player+0x10),
                  sti32::strings::Text(player+0x40),B(Word(0x18f207c)+0x359)!=0);
}
inline U __stdcall ReadGame(U out) {
    B(out+0x1a5)=trial->ranked();
    return trial->Read();
}
inline void __stdcall Sleep(U ms) {
    asyncnetwork32::schedule.Sleep(ms);
    if (!B(self+8)) return;
    U gate=trial->Step();
    if (gate) Done()=Sequence();
    B(0x18f20e4)=gate!=1;
    Word(0x18f206c)=gate==2?3:0;
    connector[1]=gate==3;
    Word(0x18f2090)=gate==3 || trial->i%2?P(connector):0;
    B(Word(0x18f207c)+0x359)=trial->Platform();
    Call(gate!=4?0xafbd10:0xafbd50,{0,0,0,0,self});
}
struct Original {
    alignas(8) U storage[0x3c/4]{},platform[0x35c/4]{};
    U queue=0;
    explicit Original(Trial& t) {
        trial=&t;
        self=t.provider?P(platform)+0x31c:P(storage);
        if (t.provider) {
            platform[0]=t.inGame()?6:0;
            queue=P(platform)+0x22c;
            Word(queue)=P(&queue);
        }
        Word(0x18f207c)=P(platform);
        Done()=Sequence()=0;
        Check(Call(0xafef10,{self})==self && Word(self)==0x13a2848);
    }
    ~Original() {
        Call(0xaf8f20,{0,self},{0});
        if (queue) {
            Check(!Word(queue+0x1c));
            U map=Word(queue+0x10);
            for (U i=0;i<Word(queue+0x14);++i) std::free(reinterpret_cast<void*>(Word(map+4*i)));
            std::free(reinterpret_cast<void*>(map));
            if (U event=Word(queue+0x2c)) asyncnetwork32::CloseEvent(event);
        }
        Word(0x18f207c)=Word(0x18f2090)=0;
    }
    bool Accept(Id sender,Id lobby,bool direct) {
        if (direct) return Call(0xafbc80,{0,self},{U(lobby),U(lobby>>32)})&255;
        return Call(0xafbcc0,{0,self},{U(sender),U(sender>>32),U(lobby),U(lobby>>32)})&255;
    }
    void Receive(Id sender,Id lobby,bool launch,bool post) {
        if (post) {
            if (launch) Call(0xb000f0,{},{P(platform),U(lobby),U(lobby>>32)});
            else {
                Id event[2]={lobby,sender};
                Call(0xb00140,{0,P(platform)},{P(event)});
            }
            Call(0xafe380,{0,0,0,0,queue});
        } else if (launch) Call(0xb02380,{0,P(platform)},{U(lobby),U(lobby>>32)});
        else Call(0xb02290,{0,0,0,0,0,P(platform)},
                  {U(sender),U(sender>>32),U(lobby),U(lobby>>32)});
    }
    bool Running() const { return Word(self+0x20)==1; }
    void Pump() {
        asyncnetwork32::Pump();
        Check(Word(self+0x20)==3 && Word(0x18f2100)==1);
    }
};
void Prepare() {
    asyncnetwork32::Prepare();
    users[2]=Func(GetId);
    slots[7]=Func(Persona);
    local=P(users);
    friends=P(slots);
    SetImport(0x10c5b20,reinterpret_cast<void*>(Friends));
    SetImport(0x10c5b30,reinterpret_cast<void*>(User));
    SetImport(0x10c54b0,reinterpret_cast<void*>(Sleep));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gamefinder32::Log));
    HookJump(0xaeea40,reinterpret_cast<void*>(ReadGame));
    HookJump(0xaef090,reinterpret_cast<void*>(Queue));
}
} // namespace inviteaccepter
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    inviteaccepter::Prepare();
    return inviteaccepter::Run<inviteaccepter::Original>(argc,argv);
}
