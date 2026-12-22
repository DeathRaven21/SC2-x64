#include "gsm_game.h"
#include "session_storage.h"
#include "../gsmsignals_fixture.h"
#include <windows.h>
namespace gsmtest {
using bvser32::Word;
template<U id> struct Handler {
    static void __cdecl Empty() { Heard(id); }
    static void __cdecl Value(U value) { Heard(id,value); }
    static void __cdecl Flag(U success,U value) { Heard(id,success&255,value); }
    static void __cdecl Player(U record,U value) { Heard(id,Word(record+16),value); }
    static U Address(int key) {
        switch (key) {
        case 0: case 1: return P(reinterpret_cast<void*>(Flag));
        case 4: return P(reinterpret_cast<void*>(Player));
        case 11: return P(reinterpret_cast<void*>(Value));
        default:return P(reinterpret_cast<void*>(Empty));
        }
    }
};
struct Original {
    U s=Call(0xad53c0);
    ~Original() {
        U head=Word(s+12);
        for (U pass=0;pass<2;++pass) {
            Call(0xae0550,{s+8});
            Check(!Word(s+16) && Word(s+12)==head && Word(head)==head &&
                  Word(head+4)==head && Word(head+8)==head);
        }
        Call(bvser32::Slot(s,2),{0,s},{1});
    }
    static U Hook(int key,U id) {
        switch (id) {
        case 1:return Handler<1>::Address(key);
        case 2:return Handler<2>::Address(key);
        case 3:return Handler<3>::Address(key);
        default:return 0;
        }
    }
    bool Add(int key,U id) { return Call(0xad4eb0,{0,s},{U(key),Hook(key,id)})&255; }
    bool Probe(int key,U id) { return Call(0xad5090,{0,s},{U(key),Hook(key,id)})&255; }
    std::vector<U> Copy(int key) {
        U pair[4]{};
        Check(Call(0xad5170,{0,s},{P(pair+1),U(key)})==P(pair+1));
        std::vector<U> out;
        for (U node=Word(pair[2]);node!=pair[2];node=Word(node)) {
            U which=0;
            for (U i=1;i<=3;++i) if (Word(node+8)==Hook(key,i)) which=i;
            Check(which && out.size()<20);
            out.push_back(which);
        }
        Check(out.size()==pair[3]);
        // The copy-failure cleanup erases only nodes in its private list.
        U next=0;
        auto erase=[&](U node) {
            U expected=Word(node);
            Check(Call(0xae26e0,{0,0,0,0,P(pair+1),P(&next)},{node})==P(&next));
            Check(next==expected);
        };
        erase(pair[2]);
        Check(pair[3]==out.size());
        if (!out.empty()) {
            U target=Word(pair[2]);
            for (U j=0;j<U(key)%out.size();++j) target=Word(target);
            erase(target);
            Check(pair[3]+1==out.size());
            std::printf(" erase%u",pair[3]);
            for (U it=Word(pair[2]);it!=pair[2];it=Word(it)) {
                Check(Word(Word(it)+4)==it && Word(Word(it+4))==it);
                for (U id=1;id<=3;++id) if (Word(it+8)==Hook(key,id)) std::printf(".%u",id);
            }
        }
        Call(key%2?0xad5050:0xad5070,{P(pair)});
        Check(!pair[2]);
        return out;
    }
    void PrintState() {
        std::printf(" state%d/%u/%u",int(Word(s+0x29c)),Word(s+0x298)&255,Word(s+0x2c));
    }
    void Fire(Trial t) {
        gsmplayer::Record player;
        Word(P(&player)+16)=t.Player();
        gsmgame::Record game;
        Word(P(&game)+0x14)=t.Value();
        U value=t.Value();
        Regs args{};
        args.ecx=s;
        args.edi=P(&value);
        if (t.Kind()==5 || t.Kind()==6)
            Call(0xad8d50,{0,s,0,0,0,value},{1,P(&game),P(&player)});
        switch (t.Kind()) {
        case 0: Check(Call(0xadbb10,args,{U(t.Success())})&255);break;
        case 1: Call(0xad8d50,{0,s,0,0,0,value},{U(t.Success()),P(&game),P(&player)});break;
        case 4: Check(Call(0xadba60,args,{P(&player)})&255);break;
        case 5: Call(0xadb7e0,{0,s});break;
        case 6: Call(0xadb940,{0,s});break;
        case 11: Check(Call(0xadbfe0,args)&255);break;
        case 13: Call(0xad7fe0,{0,s});break;
        }
    }
};
} // namespace gsmtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    storage32::Calls(0xae1c2a,0xae26e0);
    storage32::Calls(0xae055c,0xae0c30);
    storage32::Calls(0xade630,0xae0c30);
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    return gsmtest::Run<gsmtest::Original>(argc,argv);
}
